// Finds Python and runs Python problems with python/run_tests.py.
import { existsSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { pythonDir } from '../paths.ts';
import { findTests } from '../problems/python-source.ts';
import { Job, readResults } from './job.ts';
import { runProcess, type ProcessResult } from './process.ts';
import {
  DEFAULT_LIMITS, type Diagnostic, type JobKind, type JobResult, type JobSpec, type Limits, type ProgressEvent, type TestResult,
} from './types.ts';

export const PYTHON_PROGRAMS = fileURLToPath(new URL('../../python', import.meta.url));
export const REQUIREMENTS = join(PYTHON_PROGRAMS, 'requirements.txt');
/** Without the user's own packages and settings, without cache files, and without losing output when a program stops early. */
export const PYTHON_OPTIONS = ['-I', '-B', '-u'];

export interface Python {
  command: string;
  /** For example "Python 3.13.7". */
  version: string;
  /** For example "numpy 2.3.3, pandas 2.3.3". */
  packages: string;
}

export type PythonResult =
  | { ok: true; python: Python }
  | { ok: false; message: string };

// Old versions of Python run this too, so it uses nothing new.
const PROBE = `
import json, re, sys
missing, found = [], []
if sys.version_info >= (3, 11):
    import importlib
    for line in open(sys.argv[1]) if len(sys.argv) > 1 else []:
        name = re.match(r"[A-Za-z0-9_-]*", line).group()
        if not name:
            continue
        try:
            version = importlib.import_module(name).__version__
        except Exception as error:
            missing.append("%s is not installed" % name if isinstance(error, ModuleNotFoundError) and error.name == name else "%s does not work (%s)" % (name, error))
            continue
        numbers = lambda text: [int(n) for n in re.findall(r"\\d+", text)[:3]]
        limits = re.findall(r"(>=|<)([\\d.]+)", line)
        if all(numbers(version) >= numbers(v) if op == ">=" else numbers(version) < numbers(v) for op, v in limits):
            found.append("%s %s" % (name, version))
        else:
            missing.append("%s %s is installed, but %s is needed" % (name, version, line.strip()[len(name):]))
print(json.dumps({"version": list(sys.version_info[:3]), "missing": missing, "found": found}))
`;

/** Tries one interpreter. Returns why it cannot be used, or the empty string if it does not exist. */
export async function probePython(command: string, packages = true): Promise<Python | string> {
  const run = await runProcess(command, [...PYTHON_OPTIONS, '-c', PROBE, ...(packages ? [REQUIREMENTS] : [])],
    { cwd: tmpdir(), timeoutMs: 60_000, outputBytes: 64 * 1024 });
  if (run.startError) return '';
  let answer: { version: number[]; missing: string[]; found: string[] };
  try {
    answer = JSON.parse(run.stdout) as typeof answer;
  } catch {
    return run.timedOut ? 'it did not answer' : run.stderr.trim().split('\n').at(-1) || 'it does not start';
  }
  const version = `Python ${answer.version.join('.')}`;
  const [major = 0, minor = 0] = answer.version;
  if (major < 3 || (major === 3 && minor < 11)) return `it is ${version}, but 3.11 or newer is needed`;
  if (answer.missing.length > 0) return answer.missing.join(', ');
  return { command, version, packages: answer.found.join(', ') };
}

const SETUP = 'Run "npm run setup-python" in the QuantDevPrep folder';

/** Finds the Python for the problems: QDP_PYTHON, or the virtual environment in the data folder. */
export async function detectPython(override = process.env.QDP_PYTHON ?? '', folder = pythonDir()): Promise<PythonResult> {
  if (override) {
    // Programs start in another folder, so a relative path would no longer be right.
    const found = await probePython(override.includes('/') ? resolve(override) : override);
    if (typeof found !== 'string') return { ok: true, python: found };
    return { ok: false, message: `QDP_PYTHON is set to "${override}", but this Python cannot be used: ${found || 'it was not found'}.` };
  }
  const command = join(folder, 'bin/python');
  // A broken link counts as existing: the Python it was made from is gone.
  if (!existsSync(folder)) return { ok: false, message: `Python problems need Python 3.11 or newer with NumPy and pandas. ${SETUP}. It installs both for QuantDevPrep only.` };
  const found = await probePython(command);
  if (typeof found !== 'string') return { ok: true, python: found };
  return { ok: false, message: `The Python environment in ${folder} does not work: ${found || 'its Python was not found'}. ${SETUP} to repair it.` };
}

const INSTALL = process.platform === 'darwin'
  ? 'Install it from https://www.python.org/downloads/'
  : 'On Fedora, install it with: sudo dnf install python3';

/** A Python on this computer that can make the virtual environment. It does not need the packages. */
export async function findBasePython(names = ['python3', 'python3.14', 'python3.13', 'python3.12', 'python3.11']): Promise<PythonResult> {
  const reasons: string[] = [];
  for (const name of names) {
    const found = await probePython(name, false);
    if (typeof found !== 'string') return { ok: true, python: found };
    if (found) reasons.push(`${name} was found, but ${found}.`);
  }
  return { ok: false, message: `No Python 3.11 or newer was found.${reasons.length > 0 ? ` ${reasons.join(' ')}` : ''} ${INSTALL}` };
}

/** Looks for Python when it is needed. Once found, it is kept while it exists. Otherwise every call looks again, so no restart is needed after the setup. */
export function pythonFinder(detect: () => Promise<PythonResult> = detectPython): () => Promise<PythonResult> {
  let last: Promise<PythonResult> | null = null;
  return async () => {
    const known = await last;
    if (known?.ok && known.python.command.includes('/') && !existsSync(known.python.command)) last = null;
    last ??= detect().then((found) => {
      if (!found.ok) last = null;
      return found;
    });
    return last;
  };
}

/** Looks for syntax errors in every file of a folder, in place of compiling. */
export async function checkSyntax(python: Python, { root, cwd, temp, clean, timeoutMs, outputBytes }: {
  root: string; cwd: string; temp: string; clean: (text: string) => string; timeoutMs: number; outputBytes: number;
}): Promise<JobResult['compile']> {
  const path = join(temp, 'check.jsonl');
  const run = await runProcess(python.command, [...PYTHON_OPTIONS, join(PYTHON_PROGRAMS, 'run_tests.py'), root, '--check', path], { cwd, timeoutMs, outputBytes });
  if (run.startError) throw new Error(`Python could not be started: ${run.startError}`);
  const lines = await readResults(path);
  const diagnostics = lines.filter((l) => l.type === 'diagnostic').map((l): Diagnostic => ({
    kind: 'error', file: String(l.file), line: Number(l.line), column: Number(l.column), message: String(l.message), detail: String(l.detail),
  }));
  const output = clean(run.stderr);
  if (lines.at(-1)?.type !== 'end') {
    const message = run.timedOut ? `The syntax check took longer than ${timeoutMs / 1000} s and was stopped` : 'Python could not read the files';
    diagnostics.push({ kind: 'error', file: '', line: 0, column: 0, message, detail: output.trim() });
  }
  return { ok: diagnostics.length === 0, timedOut: run.timedOut, command: python.version, diagnostics, output, ms: run.ms };
}

class PythonJob extends Job<JobResult> {
  protected readonly ownFolders = [PYTHON_PROGRAMS];

  constructor(
    spec: JobSpec, kind: JobKind, private python: Python, limits: Limits, report: (event: ProgressEvent) => void, temp: string,
  ) {
    super(spec, kind, limits, report, temp);
  }

  private get command(): string[] {
    return [this.python.command, ...PYTHON_OPTIONS, join(PYTHON_PROGRAMS, 'run_tests.py'), this.root];
  }

  /** Rare, because the files were read before. For example, the computer has no memory left. */
  protected unlisted(run: ProcessResult): TestResult[] {
    const { visible, hidden } = this.testFiles;
    return ([[visible, this.spec.visibleTests], [hidden, this.hidden ?? '']] as const).flatMap(([file, text]) =>
      findTests(text).map((t): TestResult => ({
        ...this.emptyTest(t.name, file, text.slice(0, t.start).split('\n').length),
        status: run.timedOut ? 'timeout' : 'crashed', message: 'Python stopped before the first test', stderr: this.clean(run.stderr),
      })));
  }

  protected async execute(): Promise<JobResult> {
    const start = performance.now();
    const finish = (tests: TestResult[], passed: boolean): JobResult =>
      ({ language: 'python', kind: this.kind, passed, compile, tests, ms: performance.now() - start });
    this.report({ step: 'compile', state: 'active' });
    const compile = await checkSyntax(this.python, {
      root: this.root, cwd: join(this.temp, 'cwd'), temp: this.temp, clean: (text) => this.clean(text),
      timeoutMs: this.limits.compileMs, outputBytes: this.limits.outputBytes,
    });
    this.report({ step: 'compile', state: compile.ok ? 'done' : 'failed', note: `${compile.command}, ${(compile.ms / 1000).toFixed(1)} s` });
    if (!compile.ok) return finish([], false);

    const tests = await this.runTests(this.command);
    const passed = tests.length > 0 && tests.every((t) => t.status === 'passed');
    this.report({ step: 'tests', state: passed ? 'done' : 'failed', done: tests.length, total: tests.length });
    return finish(tests, passed);
  }
}

/** Runs one Python job. Rejects only if the runner itself fails. */
export function runPythonJob(
  spec: JobSpec, kind: JobKind, python: Python,
  report: (event: ProgressEvent) => void = () => {}, limits: Partial<Limits> = {},
): Promise<JobResult> {
  return Job.inTempFolder((temp) => new PythonJob(spec, kind, python, { ...DEFAULT_LIMITS, ...limits }, report, temp));
}
