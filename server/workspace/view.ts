// What the browser may see of a job. Hidden tests stay hidden: only their
// names, results, and expected and actual values leave the server.
import { splitTests } from '../problems/format.ts';
import { pythonTestBody } from '../problems/python-source.ts';
import { TEST_FILES, type Language, type Diagnostic, type JobResult, type SanitizerName, type SanitizerResult, type TestResult } from '../runner/types.ts';

export interface RunFailure {
  line: number;
  expression: string;
  expected?: string;
  actual?: string;
  table?: { columns: string[]; expected: string[][]; actual: string[][] };
}

export interface RunTest {
  name: string;
  hidden: boolean;
  status: TestResult['status'];
  ms: number | null;
  message: string;
  failures: RunFailure[];
  /** The body of a visible test that did not pass. */
  source: string;
  /** What a visible test printed, if it did not pass. */
  output: string;
}

export type RunDiagnostic = Pick<Diagnostic, 'kind' | 'file' | 'line' | 'column' | 'message' | 'detail'>;

/** The part of a result that is shown, and that a submission keeps. */
export interface RunView {
  passed: boolean;
  compile: { ok: boolean; command: string; ms: number; diagnostics: RunDiagnostic[] };
  tests: RunTest[];
  /** Only for C++, like the benchmark. */
  sanitizers?: Record<SanitizerName, SanitizerResult>;
  bench?: NonNullable<JobResult['bench']>;
  ms: number;
}

/** The lines between the braces of a test, without their indentation. */
function testBody(code: string, name: string): string {
  const test = splitTests(code, 'cpp').find((t) => t.name === name)?.code ?? '';
  const start = test.search(new RegExp(`\\bTEST\\s*\\(\\s*${name}\\s*\\)`));
  const open = test.indexOf('{', start);
  // The last piece of a file also holds everything after its test.
  const close = test.indexOf('\n}', open);
  const body = test.slice(open + 1, close === -1 ? test.lastIndexOf('}') : close).replace(/^\s*\n/, '').trimEnd();
  const lines = body.split('\n');
  const indent = Math.min(...lines.filter((l) => l.trim()).map((l) => l.search(/\S/)));
  return Number.isFinite(indent) ? lines.map((l) => l.slice(indent)).join('\n') : '';
}

const HIDDEN_TESTS = TEST_FILES.cpp.hidden;
const POSITION = /^\S+?:\d+(:\d+)?:/;

/** Drops every part of a compiler message that quotes the hidden tests. */
function withoutHiddenCode(detail: string): string {
  let hidden = false;
  return detail.split('\n').filter((line) => {
    if (line.includes(HIDDEN_TESTS)) hidden = true;
    else if (POSITION.test(line)) hidden = false;
    return !hidden;
  }).join('\n');
}

function viewDiagnostic({ kind, file, line, column, message, detail }: Diagnostic): RunDiagnostic {
  if (file === HIDDEN_TESTS || file === TEST_FILES.python.hidden)
    return { kind, file: '', line: 0, column: 0, message: `In the hidden tests: ${message}`, detail: '' };
  return { kind, file, line, column, message, detail: withoutHiddenCode(detail) };
}

function viewTest(test: TestResult, visibleTests: string, language: Language): RunTest {
  const { name, hidden, status, ms, message } = test;
  const opened = !hidden && status !== 'passed' && status !== 'not_run';
  return {
    name, hidden, status, ms, message,
    failures: test.failures.map(({ line, expression, expected, actual, table }) => ({
      line: hidden ? 0 : line, expression: hidden ? '' : expression,
      ...(expected === undefined ? {} : { expected }), ...(actual === undefined ? {} : { actual }),
      ...(table ? { table } : {}),
    })),
    source: opened ? (language === 'python' ? pythonTestBody : testBody)(visibleTests, name) : '',
    output: opened ? [test.stdout, test.stderr].filter((t) => t.trim()).join('\n').trimEnd() : '',
  };
}

function viewSanitizer({ status, message, reports }: SanitizerResult): SanitizerResult {
  const hide = (text: string): string => text.replace(new RegExp(`\\S*${HIDDEN_TESTS.split('/').pop()}(:\\d+)*`, 'g'), '(hidden test)');
  return {
    status, message,
    reports: reports.map((r) => ({ ...r, ...(r.file === HIDDEN_TESTS ? { file: '', line: 0 } : {}), title: hide(r.title), text: hide(r.text) })),
  };
}

export function toView(result: JobResult, visibleTests: string): RunView {
  const { language, compile, sanitizers, bench } = result;
  return {
    passed: result.passed,
    compile: { ok: compile.ok, command: compile.command, ms: compile.ms, diagnostics: compile.diagnostics.map(viewDiagnostic) },
    tests: result.tests.map((t) => viewTest(t, visibleTests, language)),
    ...(sanitizers ? { sanitizers: { asan: viewSanitizer(sanitizers.asan), ubsan: viewSanitizer(sanitizers.ubsan), tsan: viewSanitizer(sanitizers.tsan) } } : {}),
    ...(bench ? { bench } : {}), ms: result.ms,
  };
}
