export type SanitizerName = 'asan' | 'ubsan' | 'tsan';

export interface Checks {
  asan: boolean;
  ubsan: boolean;
  tsan: boolean;
  benchmark: boolean;
}

/** Everything one job needs. Keys of `files` and `support` are relative paths. */
export interface JobSpec {
  /** Submitted and read-only files, for example "src/order_book.cpp". */
  files: Record<string, string>;
  /** Helper headers, relative to support/. */
  support: Record<string, string>;
  visibleTests: string;
  hiddenTests?: string;
  bench?: string;
  checks: Checks;
}

/** run: visible tests only. submit: all tests, then sanitizers, then benchmark. */
export type JobKind = 'run' | 'submit';

export interface Limits {
  compileMs: number;
  testMs: number;
  /** Budget for all tests of one build together. */
  suiteMs: number;
  /** Sanitizer builds are slower, so both test limits are multiplied. */
  sanitizerFactor: number;
  benchMs: number;
  /** Captured output per process, in bytes. */
  outputBytes: number;
}

export const DEFAULT_LIMITS: Limits = {
  compileMs: 60_000,
  testMs: 10_000,
  suiteMs: 60_000,
  sanitizerFactor: 3,
  benchMs: 60_000,
  outputBytes: 64 * 1024,
};

export interface Diagnostic {
  kind: 'error' | 'warning';
  /** Empty for linker errors and for failures without a position. */
  file: string;
  line: number;
  column: number;
  message: string;
  /** Source excerpt and notes, as printed by the compiler. */
  detail: string;
}

export interface CompileResult {
  ok: boolean;
  timedOut: boolean;
  command: string;
  diagnostics: Diagnostic[];
  output: string;
  ms: number;
}

export interface TestFailure {
  file: string;
  line: number;
  expression: string;
  expected?: string;
  actual?: string;
  table?: { columns: string[]; expected: string[][]; actual: string[][] };
}

/** crashed and timeout are shown as "Stopped". */
export type TestStatus = 'passed' | 'failed' | 'crashed' | 'timeout' | 'not_run';

export interface TestResult {
  name: string;
  file: string;
  line: number;
  hidden: boolean;
  status: TestStatus;
  ms: number | null;
  failures: TestFailure[];
  /** Why the test failed or stopped, when it was not a failed check. */
  message: string;
  stdout: string;
  stderr: string;
}

export interface SanitizerReport {
  title: string;
  /** Position of the first frame in the user's own files. */
  file: string;
  line: number;
  tests: string[];
  text: string;
}

/**
 * incomplete: it ran, but could not check every test, so it is not "clean".
 * unavailable: this machine cannot run it, which does not block a stage.
 * partial: it found nothing, but its runtime cannot run some of the tests on
 * this machine. That does not block a stage either.
 */
export type SanitizerStatus =
  | 'clean' | 'errors' | 'incomplete' | 'partial' | 'unavailable' | 'disabled' | 'not_run';

export interface SanitizerResult {
  status: SanitizerStatus;
  reports: SanitizerReport[];
  message: string;
}

export interface BenchResult {
  status: 'ok' | 'failed' | 'disabled' | 'not_run';
  message: string;
  metrics?: {
    description: string;
    operations: number;
    batch: number;
    p50Ns: number;
    p99Ns: number;
    opsPerSecond: number;
  };
}

export interface JobResult {
  kind: JobKind;
  passed: boolean;
  compile: CompileResult;
  tests: TestResult[];
  sanitizers: Record<SanitizerName, SanitizerResult>;
  bench: BenchResult;
  ms: number;
}

export type StepName = 'compile' | 'tests' | 'asan_ubsan' | 'tsan' | 'bench';

export interface ProgressEvent {
  step: StepName;
  state: 'active' | 'done' | 'failed' | 'skipped';
  done?: number;
  total?: number;
  note?: string;
}
