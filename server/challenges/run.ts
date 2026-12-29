// One run of a strategy: practice, score or final.
import { join } from 'node:path';
import { readResults } from '../runner/job.ts';
import { runProcess } from '../runner/process.ts';
import { mergeReports, parseSanitizerLog } from '../runner/sanitizers.ts';
import { readSanitizerLogs, SANITIZE_FLAGS, sanitizerEnvironment, type Toolchain } from '../runner/toolchain.ts';
import type { CompileResult, Limits, ProgressEvent, SanitizerResult } from '../runner/types.ts';
import { MARKET_FILES, STRATEGY_FILE, toPoints, type Challenge, type SetName } from './format.ts';
import { Project, type DaysResult, type Tools } from './project.ts';

/** No threads are needed for a simulated day, so there is no TSan. */
export type DaySanitizers = Record<'asan' | 'ubsan', SanitizerResult>;

/** Everything about a run. Only some of it may be shown for score and final runs. */
export interface ChallengeResult {
  compile: CompileResult;
  /** null if it did not build. */
  days: DaysResult | null;
  /** null after any error. */
  points: number | null;
  /** Only for practice in C++. */
  sanitizers?: DaySanitizers;
}

const SANITIZER_OUTPUT = 1024 * 1024;

/** Runs the first day again with ASan and UBSan. */
async function checkFirstDay(project: Project, toolchain: Toolchain, challenge: Challenge, days: DaysResult): Promise<DaySanitizers> {
  const result = (name: 'asan' | 'ubsan'): SanitizerResult => (toolchain.sanitizers[name]
    ? { status: 'not_run', message: '', reports: [] } : { status: 'unavailable', message: 'Not available with this compiler on this computer', reports: [] });
  const results: DaySanitizers = { asan: result('asan'), ubsan: result('ubsan') };
  const names = (['asan', 'ubsan'] as const).filter((name) => toolchain.sanitizers[name]);
  if (names.length === 0) return results;
  const all = (status: SanitizerResult['status'], message: string): DaySanitizers => {
    for (const name of names) results[name] = { status, message, reports: [] };
    return results;
  };

  const group = { asan: 'address', ubsan: 'undefined' };
  const build = await project.buildCpp(toolchain, 'sanitized', [...SANITIZE_FLAGS, '-w', `-fsanitize=${names.map((n) => group[n]).join(',')}`]);
  if (!build.ok) return all('incomplete', `The sanitizer build failed: ${build.diagnostics.find((d) => d.kind === 'error')?.message}`);

  const seconds = challenge.timeLimitSeconds * project.limits.sanitizerFactor;
  const path = join(project.temp, 'sanitized.jsonl');
  const run = await runProcess(build.program, [path, String(challenge.sets.practice.seeds[0])], {
    cwd: project.cwd, timeoutMs: seconds * 1000, outputBytes: SANITIZER_OUTPUT, env: sanitizerEnvironment(join(project.temp, 'sanitizer-log'), toolchain.leaks),
  });
  // GCC's UBSan ignores log_path when combined with ASan and uses stderr.
  const text = `${await readSanitizerLogs(project.temp, 'sanitizer-log')}\n${run.stderr}`;
  const reports = mergeReports(parseSanitizerLog(project.clean(text), [STRATEGY_FILE.cpp, ...MARKET_FILES.cpp], 'day 1'));
  // Stopping early without a report is expected only if the normal program stops on this day too.
  const finished = (await readResults(path)).length > 0 || (days.days.length === 0 && !run.timedOut);
  const unchecked = run.timedOut ? `Stopped after ${seconds} s` : !finished ? 'The program stopped without a report' : '';
  for (const name of names) {
    const own = reports.filter((r) => r.sanitizer === name).map(({ sanitizer: _, ...r }) => r);
    const status = own.length > 0 ? 'errors' : unchecked && reports.length === 0 ? 'incomplete' : 'clean';
    results[name] = { status, reports: own, message: status === 'incomplete' ? unchecked : '' };
  }
  return results;
}

/** Builds the strategy and runs all days of one set. Rejects only if the runner itself fails. */
export function runChallenge(
  challenge: Challenge, strategy: string, kind: SetName, tools: Tools,
  report: (event: ProgressEvent) => void = () => {}, limits: Partial<Limits> = {},
): Promise<ChallengeResult> {
  return Project.with(challenge, strategy, tools, limits, async (project) => {
    report({ step: 'compile', state: 'active' });
    const compile = await project.compile();
    report({ step: 'compile', state: compile.ok ? 'done' : 'failed', note: `${compile.command}, ${(compile.ms / 1000).toFixed(1)} s` });
    const checksDay = kind === 'practice' && tools.language === 'cpp';
    const notRun: SanitizerResult = { status: 'not_run', message: '', reports: [] };
    if (!compile.ok) return { compile, days: null, points: null, ...(checksDay ? { sanitizers: { asan: notRun, ubsan: notRun } } : {}) };

    const set = challenge.sets[kind];
    report({ step: 'tests', state: 'active' });
    const days = await project.run(set.seeds, challenge.timeLimitSeconds);
    report({ step: 'tests', state: days.error ? 'failed' : 'done' });
    const result: ChallengeResult = { compile, days, points: days.average === null ? null : toPoints(days.average, set) };
    if (checksDay) {
      report({ step: 'asan_ubsan', state: 'active' });
      result.sanitizers = await checkFirstDay(project, tools.toolchain, challenge, days);
      const bad = Object.values(result.sanitizers).some((s) => s.status === 'errors' || s.status === 'incomplete');
      report({ step: 'asan_ubsan', state: bad ? 'failed' : 'done' });
    }
    return result;
  });
}
