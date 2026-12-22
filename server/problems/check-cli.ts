// Verifies the problems of the repository: npm run check-problems [-- <id> ...]
import { bundledDir } from '../paths.ts';
import { JobQueue } from '../runner/queue.ts';
import { detectToolchain } from '../runner/toolchain.ts';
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
  const found = await detectToolchain();
  if (!found.ok) {
    console.error(found.message);
    return 2;
  }
  console.log(`Compiler: ${found.toolchain.version}\n`);

  const queue = new JobQueue();
  const failed: string[] = [];
  const incomplete: string[] = [];
  for (const id of chosen) {
    const start = performance.now();
    const issues = invalid.get(id);
    let failure = issues && `invalid format\n${formatIssues(issues, '(folder)')}`;
    let note = '';
    if (!failure) {
      const result = await verifyProblem(problems.get(id)!, found.toolchain, queue);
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
  console.log(`\n${chosen.length} checked, ${chosen.length - failed.length} passed, ${failed.length} failed${failed.length > 0 ? `: ${failed.join(', ')}` : ''}`);
  if (incomplete.length > 0) console.log(`This computer's compiler cannot run every sanitizer check, so these were not fully checked: ${incomplete.join(', ')}`);
  return failed.length > 0 ? 1 : 0;
}

for (const signal of ['SIGINT', 'SIGTERM'] as const) process.on(signal, () => process.exit(130));
main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 2;
});
