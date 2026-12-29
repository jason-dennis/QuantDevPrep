// What jobs of every language share: the project folder, one process per test, and reading results.
import { mkdir, readFile, writeFile } from 'node:fs/promises';
import { constants } from 'node:os';
import { dirname, join, normalize } from 'node:path';
import { runProcess, type ProcessResult } from './process.ts';
import { makeTempFolder, removeTempFolder } from './temp.ts';
import {
  TEST_FILES, type JobKind, type JobResult, type JobSpec, type Limits, type ProgressEvent, type TestFailure, type TestResult,
} from './types.ts';

export type Line = Record<string, unknown> & { type: string };

/** Reads a results file. The last line may be incomplete after a crash. */
export async function readResults(path: string): Promise<Line[]> {
  const text = await readFile(path, 'utf8').catch(() => '');
  const lines: Line[] = [];
  for (const line of text.split('\n')) {
    try {
      if (line) lines.push(JSON.parse(line) as Line);
    } catch {
      break;
    }
  }
  return lines;
}

/** Removes these folders, and "./" in front of positions. */
export const withoutFolders = (text: string, folders: string[]): string =>
  folders.reduce((all, folder) => all.replaceAll(`${folder}/`, ''), text).replace(/(^|[\s(])\.\/(?=\S+:\d)/gm, '$1');

function safePath(path: string): string {
  const clean = normalize(path);
  if (!path || clean.startsWith('..') || clean.startsWith('/') || clean.includes('\0'))
    throw new Error(`Unsafe path: ${path}`);
  return clean;
}

export function signalName(number: number): string {
  const entry = Object.entries(constants.signals).find(([, value]) => value === number);
  const name = entry?.[0] ?? `signal ${number}`;
  const meaning: Record<string, string> = {
    SIGSEGV: 'invalid memory access', SIGBUS: 'invalid memory access', SIGFPE: 'arithmetic error',
    SIGILL: 'illegal instruction', SIGTRAP: 'trap', SIGABRT: 'aborted', SIGKILL: 'killed',
  };
  return meaning[name] ? `${name} (${meaning[name]})` : name;
}

function toFailure(line: Line): TestFailure {
  const failure: TestFailure = {
    file: String(line.file), line: Number(line.line), expression: String(line.expression),
  };
  if ('expected' in line) {
    failure.expected = String(line.expected);
    failure.actual = String(line.actual);
  }
  if ('columns' in line) {
    failure.table = {
      columns: (line.columns as string[][])[0] ?? [],
      expected: line.expectedRows as string[][],
      actual: line.actualRows as string[][],
    };
  }
  return failure;
}

/** One job: a temporary project folder and the tests in it. */
export abstract class Job<Result extends JobResult> {
  /** The project folder, inside `temp`. */
  protected readonly root: string;

  constructor(
    protected spec: JobSpec, protected kind: JobKind, protected limits: Limits,
    protected report: (event: ProgressEvent) => void, protected temp: string,
  ) {
    this.root = join(temp, 'project');
  }

  /** Runs the job made by `create` in a new temporary folder, which is always removed. */
  static async inTempFolder<Result extends JobResult>(create: (temp: string) => Job<Result>): Promise<Result> {
    // The real path, because sanitizers print real paths and /var is a link on macOS.
    const temp = makeTempFolder('job');
    try {
      const job = create(temp);
      await job.writeFiles();
      return await job.execute();
    } finally {
      await removeTempFolder(temp);
    }
  }

  protected abstract execute(): Promise<Result>;
  /** Folders of the app that are removed from text for the user. */
  protected abstract readonly ownFolders: string[];
  /** The tests of a program that stopped before it could list them. */
  protected abstract unlisted(run: ProcessResult): TestResult[];

  protected get testFiles(): { visible: string; hidden: string } {
    return TEST_FILES[this.spec.language];
  }

  protected get hidden(): string | undefined {
    return this.kind === 'submit' ? this.spec.hiddenTests : undefined;
  }

  private async writeFiles(): Promise<void> {
    const all: [string, string][] = [
      ...Object.entries(this.spec.files),
      ...Object.entries(this.spec.support).map(([p, text]): [string, string] => [`support/${safePath(p)}`, text]),
      [this.testFiles.visible, this.spec.visibleTests],
    ];
    if (this.hidden !== undefined) all.push([this.testFiles.hidden, this.hidden]);
    if (this.kind === 'submit' && this.spec.bench !== undefined) all.push(['bench.cpp', this.spec.bench]);
    for (const [path, text] of all) {
      const target = join(this.root, safePath(path));
      await mkdir(dirname(target), { recursive: true });
      await writeFile(target, text);
    }
    // Tests start in an empty folder, away from the sources.
    await mkdir(join(this.temp, 'cwd'));
  }

  /** Removes the temporary folder from text that is shown to the user. */
  protected clean(text: string): string {
    return withoutFolders(text, [this.root, this.temp, ...this.ownFolders]);
  }

  protected emptyTest(name: string, file: string, line: number): TestResult {
    return {
      name, file, line, hidden: file === this.testFiles.hidden, status: 'not_run', ms: null,
      failures: [], message: '', stdout: '', stderr: '',
    };
  }

  /** Lists the tests. `command` is the program in front of the arguments of the test program. */
  protected async listTests(command: string[]): Promise<{ tests: TestResult[]; ok: boolean }> {
    const path = join(this.temp, 'list.jsonl');
    const run = await runProcess(command[0]!, [...command.slice(1), '--list', path], {
      cwd: join(this.temp, 'cwd'), timeoutMs: this.limits.testMs, outputBytes: this.limits.outputBytes,
    });
    const lines = await readResults(path);
    if (lines.at(-1)?.type === 'end') {
      const tests = lines.filter((l) => l.type === 'test')
        .map((l) => this.emptyTest(String(l.name), String(l.file), Number(l.line)));
      return { tests, ok: true };
    }
    return { tests: this.unlisted(run), ok: false };
  }

  protected async runTest(command: string[], listed: TestResult, index: number): Promise<TestResult> {
    const path = join(this.temp, `test-${index}.jsonl`);
    const run = await runProcess(command[0]!, [...command.slice(1), '--run', String(index), path], {
      cwd: join(this.temp, 'cwd'), timeoutMs: this.limits.testMs, outputBytes: this.limits.outputBytes,
    });
    const lines = await readResults(path);
    const find = (type: string): Line | undefined => lines.find((l) => l.type === type);
    const failures = lines.filter((l) => l.type === 'failure').slice(0, 20).map(toFailure);
    const end = find('end');
    const exception = find('exception');
    const recorded = find('signal');
    const signal = recorded ? Number(recorded.signal) : run.signal ? constants.signals[run.signal] : 0;

    let status: TestResult['status'] = 'passed';
    let message = '';
    if (run.timedOut) message = `Stopped after ${this.limits.testMs / 1000} s`;
    else if (signal) message = `Crashed with ${signalName(signal)}`;
    else if (exception) message = `Uncaught exception: ${String(exception.message)}`;
    else if (!end) message = `The program exited early with code ${run.code}`;

    if (failures.length > 0 || exception) status = 'failed';
    else if (run.timedOut) status = 'timeout';
    else if (signal || !end) status = 'crashed';
    return {
      ...listed, status, message, failures,
      ms: end ? Number(end.ms) : null,
      stdout: this.clean(run.stdout), stderr: this.clean(run.stderr),
    };
  }

  protected async runTests(command: string[]): Promise<TestResult[]> {
    const listed = await this.listTests(command);
    if (!listed.ok) return listed.tests;
    const results: TestResult[] = [];
    const deadline = performance.now() + this.limits.suiteMs;
    const total = listed.tests.length;
    for (const [i, test] of listed.tests.entries()) {
      this.report({ step: 'tests', state: 'active', done: i, total });
      results.push(performance.now() < deadline
        ? await this.runTest(command, test, i)
        : { ...test, message: 'Not run, because the earlier tests used all the time' });
    }
    return results;
  }
}
