// Verifies the problems of the repository: npm run check-problems [-- <id> ...]
import { bundledDir } from '../paths.ts';
import { JobQueue } from '../runner/queue.ts';
import { findRunner, type Runner } from '../runner/languages.ts';
import { pythonFinder } from '../runner/python.ts';
import { detectToolchain } from '../runner/toolchain.ts';
import type { Language } from '../runner/types.ts';
import { formatIssues, loadBundled } from './bundled.ts';
import { verifyProblem } from './verify.ts';

async function main(): Promise<number> {
  const root = bundledDir();
  const { problems, skipped } = await loadBundled(root);
  const invalid = new Map(skipped.map((s) => [s.folder, s.issues]));
  const all = [...problems.keys(), ...invalid.keys()].sort();
  const ids = [...new Set(process.argv.slice(2))];
  const unknown = ids.filter((id) => !all.includes(id));
  if (unknown.length > 0) {
    console.error(`Not found in ${root}: ${unknown.join(', ')}`);
    return 2;
  }
  const chosen = ids.length > 0 ? ids : all;
  if (chosen.length === 0) {
    console.log(`There are no problems in ${root}.`);
    return 0;
  }
  // Each language needs only its own tools. Without them, the other one is still checked.
  const runners = new Map<Language, Runner>();
  for (const language of ['cpp', 'python'] as const) {
    if (!chosen.some((id) => problems.get(id)?.manifest.language === language)) continue;
    const found = language === 'cpp'
      ? await findRunner('cpp', { toolchain: await detectToolchain(), python: pythonFinder() })
      : await findRunner('python', { toolchain: { ok: false, message: '' }, python: pythonFinder() });
    if (found.ok) runners.set(language, found.runner);
    console.log(found.ok ? `${language === 'cpp' ? 'Compiler' : 'Python'}: ${found.runner.version.replace(/^Python /, '')}` : found.message);
  }
  console.log();

  const queue = new JobQueue();
  const failed: string[] = [];
  const incomplete: string[] = [];
  const unchecked: string[] = [];
  for (const id of chosen) {
    const start = performance.now();
    const issues = invalid.get(id);
    let failure = issues && `invalid format\n${formatIssues(issues, '(folder)')}`;
    let note = '';
    if (!failure) {
      const problem = problems.get(id)!;
      const runner = runners.get(problem.manifest.language);
      if (!runner) {
        unchecked.push(id);
        console.log(`NOT CHECKED  ${id}`);
        continue;
      }
      const result = await verifyProblem(problem, runner, queue);
      if (!result.ok) {
        const { stage, stageTitle, reason, output } = result.failure;
        failure = `stage ${stage}, ${stageTitle}: ${reason}\n\n${output}\n`;
      } else if (result.verification.notChecked.length > 0) {
        note = `, not fully checked: ${result.verification.notChecked.join(', ')}`;
        incomplete.push(id);
      }
    }
    if (failure) failed.push(id);
    console.log(`${failure ? 'FAILED' : 'passed'}  ${id} (${((performance.now() - start) / 1000).toFixed(1)} s${note})${failure ? `: ${failure}` : ''}`);
  }
  console.log(`\n${chosen.length - unchecked.length} checked, ${chosen.length - unchecked.length - failed.length} passed, ${failed.length} failed${failed.length > 0 ? `: ${failed.join(', ')}` : ''}`);
  if (incomplete.length > 0) console.log(`This computer's compiler cannot run every sanitizer check, so these were not fully checked: ${incomplete.join(', ')}`);
  if (unchecked.length > 0) console.log(`Not checked, because their language does not work on this computer: ${unchecked.join(', ')}`);
  return failed.length > 0 ? 1 : unchecked.length > 0 ? 2 : 0;
}

for (const signal of ['SIGINT', 'SIGTERM'] as const) process.on(signal, () => process.exit(130));
main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 2;
});
