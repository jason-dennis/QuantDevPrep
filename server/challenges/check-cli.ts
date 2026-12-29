// Verifies the trading challenges of the repository: npm run check-challenges [-- <id> ...]
// The simple strategy and the reference must still give the stored results, in time.
import { challengesDir } from '../paths.ts';
import { formatIssues } from '../problems/bundled.ts';
import { pythonFinder } from '../runner/python.ts';
import { detectToolchain } from '../runner/toolchain.ts';
import type { CompileResult, Language } from '../runner/types.ts';
import { SET_NAMES, type Challenge } from './format.ts';
import { loadChallenges } from './load.ts';
import { findTools, Project, type Tools } from './project.ts';

/** How far a result may be away from the stored one, as a part of reference - baseline. */
const TOLERANCE = 0.01;

const buildError = ({ diagnostics }: CompileResult): string => {
  const first = diagnostics.find((d) => d.kind === 'error');
  return `it does not build: ${first?.file ? `${first.file}:${first.line} ` : ''}${first?.message ?? ''}`;
};

/** Runs all strategies of a challenge. Returns what is wrong, and one line for each run of the reference. */
async function check(challenge: Challenge, tools: Tools): Promise<{ problems: string[]; notes: string[] }> {
  const problems: string[] = [];
  const notes: string[] = [];
  const { timeLimitSeconds: limit, sets } = challenge;
  for (const name of ['baseline', 'reference', 'starter'] as const) {
    await Project.with(challenge, challenge[name], tools, {}, async (project) => {
      const compiled = await project.compile();
      if (!compiled.ok) {
        problems.push(`${name}: ${buildError(compiled)}`);
        return;
      }
      for (const setName of SET_NAMES) {
        const set = sets[setName];
        const { average, error, ms } = await project.run(set.seeds, limit);
        const label = `${name}, ${setName}`;
        const time = `${(ms / 1000).toFixed(2)} s of ${limit} s`;
        if (average === null) problems.push(`${label}: ${error}`);
        // The program is stopped at the limit, but its last day can end in the same moment.
        else if (ms > limit * 1000) problems.push(`${label}: too slow, ${time}`);
        else if (name !== 'starter') {
          const off = Math.abs(average - set[name]) / (set.reference - set.baseline);
          if (off > TOLERANCE) problems.push(`${label}: the result is ${average}, but ${set[name]} is stored. This is ${(100 * off).toFixed(1)} % of the distance between baseline and reference, and at most ${100 * TOLERANCE} % is allowed`);
          else if (name === 'reference') notes.push(`${label}: ${average.toFixed(4)}, ${time}`);
        }
      }
    });
  }
  return { problems, notes };
}

async function main(): Promise<number> {
  const root = challengesDir();
  const { challenges, skipped } = await loadChallenges(root);
  const invalid = new Map(skipped.map((s) => [s.folder, s.issues]));
  const all = [...challenges.keys(), ...invalid.keys()].sort();
  const ids = [...new Set(process.argv.slice(2))];
  const unknown = ids.filter((id) => !all.includes(id));
  if (unknown.length > 0) {
    console.error(`Not found in ${root}: ${unknown.join(', ')}`);
    return 2;
  }
  const chosen = ids.length > 0 ? ids : all;
  if (chosen.length === 0) {
    console.log(`There are no challenges in ${root}.`);
    return 0;
  }
  // Each language needs only its own tools. Without them, the other one is still checked.
  const tools = new Map<Language, Tools>();
  for (const language of ['cpp', 'python'] as const) {
    if (!chosen.some((id) => challenges.get(id)?.language === language)) continue;
    const found = await findTools(language, { toolchain: language === 'cpp' ? await detectToolchain() : { ok: false, message: '' }, python: pythonFinder() });
    if (found.ok) tools.set(language, found.tools);
    console.log(found.ok ? `${language === 'cpp' ? 'Compiler' : 'Python'}: ${found.tools.version.replace(/^Python /, '')}` : found.message);
  }
  console.log();

  const failed: string[] = [];
  const unchecked: string[] = [];
  for (const id of chosen) {
    const start = performance.now();
    const issues = invalid.get(id);
    let problems = issues ? [`invalid format\n${formatIssues(issues, '(folder)')}`] : [];
    let notes: string[] = [];
    if (!issues) {
      const challenge = challenges.get(id)!;
      const own = tools.get(challenge.language);
      if (!own) {
        unchecked.push(id);
        console.log(`NOT CHECKED  ${id}`);
        continue;
      }
      ({ problems, notes } = await check(challenge, own));
    }
    if (problems.length > 0) failed.push(id);
    console.log(`${problems.length > 0 ? 'FAILED' : 'passed'}  ${id} (${((performance.now() - start) / 1000).toFixed(1)} s)`);
    for (const line of [...problems, ...notes]) console.log(`    ${line}`);
  }
  const checked = chosen.length - unchecked.length;
  console.log(`\n${checked} checked, ${checked - failed.length} passed, ${failed.length} failed${failed.length > 0 ? `: ${failed.join(', ')}` : ''}`);
  if (unchecked.length > 0) console.log(`Not checked, because their language does not work on this computer: ${unchecked.join(', ')}`);
  return failed.length > 0 ? 1 : unchecked.length > 0 ? 2 : 0;
}

for (const signal of ['SIGINT', 'SIGTERM'] as const) process.on(signal, () => process.exit(130));
main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 2;
});
