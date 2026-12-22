import type { JobQueue } from '../runner/queue.ts';
import { formatResult } from '../runner/text.ts';
import type { Runner } from '../runner/languages.ts';
import type { JobResult, JobSpec, Limits, ProgressEvent, SanitizerName, SanitizerResult, StepName } from '../runner/types.ts';
import type { Problem } from './format.ts';

/** What verification learned. Stored next to the problem. */
export interface Verification {
  verifiedAt: string;
  /** The compiler, or the Python with its packages. */
  compiler: string;
  /** Enabled sanitizers that this computer could not run, or not for every test. */
  notChecked: SanitizerName[];
  stages: { visibleTests: string[]; hiddenTests: string[] }[];
}

export interface VerificationFailure {
  stage: number;
  stageTitle: string;
  reason: string;
  output: string;
}

export interface VerificationProgress {
  stage: number;
  stages: number;
  /** The newest event. */
  event: ProgressEvent;
  /** The newest event of every step of this stage so far. */
  steps: Partial<Record<StepName, ProgressEvent>>;
}

/** One stage of a problem with the given editable files. */
export function stageSpec(problem: Problem, stage: number, editable: Record<string, string>): JobSpec {
  const { manifest, starter, support } = problem;
  const { visibleTests, hiddenTests, bench } = problem.stages[stage]!;
  const readOnly = Object.fromEntries(manifest.readOnly.map((name) => [name, starter[name]!]));
  return {
    language: manifest.language,
    // Read-only files come last, so nothing can take their place.
    files: { ...editable, ...readOnly },
    support, visibleTests, checks: manifest.checks,
    ...(hiddenTests === undefined ? {} : { hiddenTests }), ...(bench === undefined ? {} : { bench }),
  };
}

const sanitizersOf = (result: JobResult): [SanitizerName, SanitizerResult][] =>
  Object.entries(result.sanitizers ?? {}) as [SanitizerName, SanitizerResult][];

function failureReason(result: JobResult, spec: JobSpec): string {
  if (!result.compile.ok && result.language === 'python') return result.compile.timedOut ? 'The syntax check of the model solution took too long.' : 'The model solution has a syntax error.';
  if (!result.compile.ok) return result.compile.timedOut ? 'Compiling the model solution took too long.' : 'The model solution does not compile.';
  if (result.tests.length === 0) return 'The test files contain no tests.';
  const failed = result.tests.filter((t) => t.status !== 'passed');
  if (failed.length > 0) return `${failed.length} of ${result.tests.length} tests did not pass: ${failed.map((t) => t.name).join(', ')}.`;
  const labels = { asan: 'ASan', ubsan: 'UBSan', tsan: 'TSan' };
  for (const [name, s] of sanitizersOf(result)) {
    if (s.status === 'errors') return `${labels[name]} found a problem: ${s.reports.map((r) => r.title).join(', ')}.`;
    if (s.status === 'incomplete') return `${labels[name]} could not check everything. ${s.message}`;
  }
  if (spec.checks.benchmark && spec.bench !== undefined && result.bench?.status !== 'ok') return `The benchmark failed. ${result.bench?.message}`;
  return '';
}

/** Runs every stage with its model solution. Stops at the first stage that fails. */
export async function verifyProblem(
  problem: Problem, runner: Runner, queue: JobQueue,
  report: (progress: VerificationProgress) => void = () => {}, limits: Partial<Limits> = {},
): Promise<{ ok: true; verification: Verification } | { ok: false; failure: VerificationFailure }> {
  const stages: Verification['stages'] = [];
  const notChecked = new Set<SanitizerName>();
  for (const [i, stage] of problem.stages.entries()) {
    const spec = stageSpec(problem, i, stage.solution);
    let steps: VerificationProgress['steps'] = {};
    const result = await queue.add(() => runner.run(spec, 'submit', (event) => {
      steps = { ...steps, [event.step]: event };
      report({ stage: i + 1, stages: problem.stages.length, event, steps });
    }, limits));
    const reason = failureReason(result, spec);
    if (reason) return { ok: false, failure: { stage: i + 1, stageTitle: stage.title, reason, output: formatResult(result) } };
    for (const [name, s] of sanitizersOf(result))
      if (s.status === 'unavailable' || s.status === 'partial') notChecked.add(name);
    const names = (hidden: boolean): string[] => result.tests.filter((t) => t.hidden === hidden).map((t) => t.name);
    stages.push({ visibleTests: names(false), hiddenTests: names(true) });
  }
  return {
    ok: true,
    verification: {
      verifiedAt: new Date().toISOString(),
      compiler: runner.version,
      notChecked: [...notChecked],
      stages,
    },
  };
}
