// Builds and runs C++. Python has its own runner in python.ts.
import { mkdir } from 'node:fs/promises';
import { availableParallelism } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { linkDiagnostic, parseDiagnostics } from './diagnostics.ts';
import { Job, readResults } from './job.ts';
import { runProcess, type ProcessResult } from './process.ts';
import { mergeReports, parseSanitizerLog } from './sanitizers.ts';
import { SANITIZE_FLAGS, readSanitizerLogs, sanitizerEnvironment, type Toolchain } from './toolchain.ts';
import {
  DEFAULT_LIMITS, type BenchResult, type CompileResult, type CppResult, type JobKind, type JobSpec,
  type Limits, type ProgressEvent, type SanitizerName, type SanitizerResult, type TestResult,
} from './types.ts';

const HEADERS = fileURLToPath(new URL('../../cpp', import.meta.url));
const BENCH = 'bench.cpp';
const SOURCE = /\.(cpp|cc|cxx)$/;
const SANITIZER_OUTPUT = 1024 * 1024;
const WARNINGS = ['-Wall', '-Wextra'];

/** A C++ job: one or more builds of the project folder. */
class CppJob extends Job<CppResult> {
  protected readonly ownFolders = [HEADERS];

  constructor(
    spec: JobSpec, kind: JobKind, private toolchain: Toolchain, limits: Limits, report: (event: ProgressEvent) => void, temp: string,
  ) {
    super(spec, kind, limits, report, temp);
  }

  private async build(name: string, flags: string[], sources: string[]): Promise<CompileResult & { program: string }> {
    const { command } = this.toolchain;
    const base = ['-std=c++20', '-pthread', ...flags];
    const include = ['-I.', '-Iinclude', '-Isupport', '-isystem', HEADERS];
    const out = join(this.temp, name);
    await mkdir(out);
    const start = performance.now();
    const options = { cwd: this.root, timeoutMs: this.limits.compileMs, outputBytes: 256 * 1024 };

    const results: ProcessResult[] = [];
    const objects = sources.map((_, i) => join(out, `${i}.o`));
    let next = 0;
    const worker = async (): Promise<void> => {
      for (let i = next++; i < sources.length; i = next++) {
        results[i] = await runProcess(command, [
          ...base, ...include, '-fdiagnostics-color=never', '-c', sources[i]!, '-o', objects[i]!,
        ], options);
      }
    };
    await Promise.all(Array.from({ length: Math.min(4, availableParallelism()) }, worker));

    let output = results.map((r) => r.startError || r.stderr).join('');
    let timedOut = results.some((r) => r.timedOut);
    let ok = results.every((r) => r.code === 0);
    const diagnostics = parseDiagnostics(output);
    const program = join(out, 'program');
    if (ok) {
      const link = await runProcess(command, [...base, ...objects, '-o', program], options);
      ok = link.code === 0;
      timedOut = link.timedOut;
      output += link.stderr;
      if (!ok && !timedOut) diagnostics.push(linkDiagnostic(link.stderr));
    }
    if (!ok && !diagnostics.some((d) => d.kind === 'error')) {
      const message = timedOut
        ? `Compiling took longer than ${this.limits.compileMs / 1000} s and was stopped`
        : 'The compiler failed';
      diagnostics.push({ kind: 'error', file: '', line: 0, column: 0, message, detail: output.trim() });
    }
    return {
      ok, timedOut, program,
      command: `${command} ${['-std=c++20', ...flags].join(' ')}`,
      diagnostics: diagnostics.map((d) => ({
        ...d, file: this.clean(d.file), message: this.clean(d.message), detail: this.clean(d.detail),
      })),
      output: this.clean(output),
      ms: performance.now() - start,
    };
  }

  private testSources(): string[] {
    return [
      ...Object.keys(this.spec.files).filter((f) => SOURCE.test(f)),
      this.testFiles.visible, ...(this.hidden !== undefined ? [this.testFiles.hidden] : []),
      join(HEADERS, 'test_main.cpp'),
    ];
  }

  protected unlisted(run: ProcessResult): TestResult[] {
    const { visible, hidden } = this.testFiles;
    // A global object can crash or hang before main(). Take the names from the source.
    const tests: TestResult[] = [];
    for (const [file, text] of [[visible, this.spec.visibleTests], [hidden, this.hidden]] as const) {
      text?.split('\n').forEach((line, i) => {
        const name = /^\s*TEST\((\w+)\)/.exec(line)?.[1];
        if (name) tests.push(this.emptyTest(name, file, i + 1));
      });
    }
    for (const test of tests) {
      test.status = run.timedOut ? 'timeout' : 'crashed';
      test.message = run.timedOut ? 'The program hung before the first test' : 'The program stopped before the first test';
      test.stderr = this.clean(run.stderr);
    }
    return tests;
  }

  /** Runs the tests again in one sanitizer build. */
  private async runSanitizers(
    step: 'asan_ubsan' | 'tsan', names: SanitizerName[], tests: TestResult[],
  ): Promise<Partial<Record<SanitizerName, SanitizerResult>>> {
    const all = (status: SanitizerResult['status'], message: string) =>
      Object.fromEntries(names.map((n) => [n, { status, message, reports: [] }]));
    this.report({ step, state: 'active', note: 'Compiling' });
    const group = { asan: 'address', ubsan: 'undefined', tsan: 'thread' };
    const flags = [...SANITIZE_FLAGS, '-w', '-DQDP_SANITIZED', `-fsanitize=${names.map((n) => group[n]).join(',')}`];
    const build = await this.build(step, flags, this.testSources());
    if (!build.ok) {
      this.report({ step, state: 'failed', note: 'Build failed' });
      return all('incomplete', `The sanitizer build failed: ${build.diagnostics.find((d) => d.kind === 'error')?.message}`);
    }

    const files = [...Object.keys(this.spec.files), this.testFiles.visible, this.testFiles.hidden];
    const prefix = step === 'tsan' ? this.toolchain.tsanPrefix : [];
    const timeoutMs = this.limits.testMs * this.limits.sanitizerFactor;
    const deadline = performance.now() + this.limits.suiteMs * this.limits.sanitizerFactor;
    const found = [];
    const unchecked: string[] = [];
    /** Tests that only the bug in this TSan stopped. */
    const cannotWait: string[] = [];
    for (const [i, test] of tests.entries()) {
      this.report({ step, state: 'active', done: i, total: tests.length });
      // A test that hangs in the normal build would only hang again here.
      if (test.status === 'timeout' || performance.now() > deadline) {
        unchecked.push(test.name);
        continue;
      }
      const results = join(this.temp, `${step}-${i}.jsonl`);
      const log = `${step}-${i}-log`;
      const [command, ...args] = [...prefix, build.program, '--run', String(i), results];
      const run = await runProcess(command!, args, {
        cwd: join(this.temp, 'cwd'), timeoutMs, outputBytes: SANITIZER_OUTPUT,
        env: sanitizerEnvironment(join(this.temp, log), this.toolchain.leaks),
      });
      // GCC's UBSan ignores log_path when combined with ASan and uses stderr.
      const text = `${await readSanitizerLogs(this.temp, log)}\n${run.stderr}`;
      const reports = parseSanitizerLog(this.clean(text), files, test.name);
      found.push(...reports);
      const finished = (await readResults(results)).at(-1)?.type === 'end';
      // Stopping early without a report is expected only if the test also crashes normally.
      const stopped = (run.timedOut || !finished) && test.status !== 'crashed';
      if (reports.length > 0 || !(stopped || run.stderrCut)) continue;
      const knownCrash = step === 'tsan' && this.toolchain.tsanCannotWait && run.signal === 'SIGILL';
      (knownCrash ? cannotWait : unchecked).push(test.name);
    }

    const merged = mergeReports(found);
    const result: Partial<Record<SanitizerName, SanitizerResult>> = {};
    for (const name of names) {
      const reports = merged.filter((r) => r.sanitizer === name).map(({ sanitizer: _, ...r }) => r);
      result[name] = {
        reports,
        status: reports.length > 0 ? 'errors' : unchecked.length > 0 ? 'incomplete' : cannotWait.length > 0 ? 'partial' : 'clean',
        message: [
          unchecked.length > 0 && `Could not check: ${unchecked.join(', ')}`,
          cannotWait.length > 0 && `The TSan of this compiler crashes when a thread waits, so it could not check: ${cannotWait.join(', ')}`,
        ].filter(Boolean).join('\n'),
      };
    }
    const bad = Object.values(result).some((r) => r.status !== 'clean' && r.status !== 'partial');
    this.report({ step, state: bad ? 'failed' : 'done', done: tests.length, total: tests.length });
    return result;
  }

  private async runBench(): Promise<BenchResult> {
    this.report({ step: 'bench', state: 'active' });
    const sources = [
      ...Object.keys(this.spec.files).filter((f) => SOURCE.test(f)), BENCH, join(HEADERS, 'bench_main.cpp'),
    ];
    const build = await this.build('bench', ['-O2', '-DNDEBUG', '-w'], sources);
    const failed = (message: string): BenchResult => {
      this.report({ step: 'bench', state: 'failed', note: message });
      return { status: 'failed', message };
    };
    if (!build.ok) return failed(`The benchmark did not build: ${build.diagnostics.find((d) => d.kind === 'error')?.message}`);
    const path = join(this.temp, 'bench.jsonl');
    const run = await runProcess(build.program, [path], {
      cwd: join(this.temp, 'cwd'), timeoutMs: this.limits.benchMs, outputBytes: this.limits.outputBytes,
    });
    if (run.timedOut) return failed(`Stopped after ${this.limits.benchMs / 1000} s`);
    const line = (await readResults(path)).find((l) => l.type === 'bench');
    if (!line || run.code !== 0) return failed(this.clean(run.stderr).trim() || 'The benchmark crashed');
    this.report({ step: 'bench', state: 'done' });
    return {
      status: 'ok', message: '',
      metrics: {
        description: String(line.description), operations: Number(line.operations), batch: Number(line.batch),
        p50Ns: Number(line.p50Ns), p99Ns: Number(line.p99Ns), opsPerSecond: Number(line.opsPerSecond),
      },
    };
  }

  protected async execute(): Promise<CppResult> {
    const start = performance.now();
    const { checks } = this.spec;
    const { sanitizers: available } = this.toolchain;
    const submit = this.kind === 'submit';
    const initial = (name: SanitizerName): SanitizerResult => ({
      status: !checks[name] ? 'disabled' : !available[name] ? 'unavailable' : 'not_run',
      reports: [],
      message: checks[name] && !available[name] ? 'Not available with this compiler on this computer' : '',
    });
    const sanitizers = { asan: initial('asan'), ubsan: initial('ubsan'), tsan: initial('tsan') };
    const hasBench = checks.benchmark && this.spec.bench !== undefined;
    let bench: BenchResult = { status: hasBench ? 'not_run' : 'disabled', message: '' };

    this.report({ step: 'compile', state: 'active' });
    const { program, ...compile } = await this.build('normal', ['-O1', ...WARNINGS], this.testSources());
    this.report({ step: 'compile', state: compile.ok ? 'done' : 'failed', note: `${compile.command}, ${(compile.ms / 1000).toFixed(1)} s` });
    const finish = (tests: TestResult[], passed: boolean): CppResult =>
      ({ language: 'cpp', kind: this.kind, passed, compile, tests, sanitizers, bench, ms: performance.now() - start });
    if (!compile.ok) return finish([], false);

    const tests = await this.runTests([program]);
    const testsPassed = tests.length > 0 && tests.every((t) => t.status === 'passed');
    this.report({ step: 'tests', state: testsPassed ? 'done' : 'failed', done: tests.length, total: tests.length });
    if (!submit) return finish(tests, testsPassed);

    // Without any tests nothing would be checked, so nothing may look clean.
    if (tests.length > 0) {
      for (const [step, group] of [['asan_ubsan', ['asan', 'ubsan']], ['tsan', ['tsan']]] as const) {
        const names = group.filter((n) => sanitizers[n].status === 'not_run');
        if (names.length > 0) Object.assign(sanitizers, await this.runSanitizers(step, names, tests));
        else this.report({ step, state: 'skipped', note: group.some((n) => checks[n]) ? 'Not available' : 'Not enabled' });
      }
    }
    const allClean = Object.values(sanitizers).every((s) => ['clean', 'partial', 'unavailable', 'disabled'].includes(s.status));
    const passed = testsPassed && allClean;
    if (hasBench && passed) bench = await this.runBench();
    else this.report({ step: 'bench', state: 'skipped', note: hasBench ? 'Not run' : 'No benchmark in this stage' });
    return finish(tests, passed);
  }
}

/** Builds and runs one C++ job. Rejects only if the runner itself fails. */
export function runJob(
  spec: JobSpec, kind: JobKind, toolchain: Toolchain,
  report: (event: ProgressEvent) => void = () => {}, limits: Partial<Limits> = {},
): Promise<CppResult> {
  return Job.inTempFolder((temp) => new CppJob(spec, kind, toolchain, { ...DEFAULT_LIMITS, ...limits }, report, temp));
}
