import { describe, expect, test } from 'vitest';
import { parseProblem, splitTests, testNames } from '../../server/problems/format.ts';
import { moduleNameIssue, pythonTestBody } from '../../server/problems/python-source.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { pythonFiles, pythonManifest } from '../dummy/python-problem.ts';

type Files = Record<string, string>;
const parse = (files: Files) => parseProblem(new Map(Object.entries(files)));
const change = (edit: (files: Files) => void, files = pythonFiles()): string => {
  edit(files);
  return parse(files).issues.map((i) => `${i.path}: ${i.message}`).join('\n');
};
const manifest = (edit: (m: Record<string, any>) => void): string => change((f) => {
  const m = pythonManifest();
  edit(m);
  f['problem.json'] = JSON.stringify(m);
});

describe('Python format', () => {
  test('the dummy problem is valid, and no language means C++', () => {
    expect(parse(pythonFiles())).toMatchObject({ issues: [], problem: { manifest: { language: 'python' } } });
    expect(parse(dummyFiles()).problem!.manifest.language).toBe('cpp');
    const explicit = { ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), language: 'cpp' }) };
    expect(parse(explicit)).toEqual(parse(dummyFiles()));
  });

  test('the language and the checks', () => {
    // One clear message, and no others because of the unknown language.
    expect(manifest((m) => { m.language = 'Python'; })).toBe('problem.json: "language" must be "cpp" or "python". Without this field, it is a C++ problem.');
    expect(manifest((m) => { m.checks.asan = true; m.checks.benchmark = true; })).toBe(
      'problem.json: "checks.asan" must be false, because Python problems have no sanitizers and no benchmark.\nproblem.json: "checks.benchmark" must be false, because Python problems have no sanitizers and no benchmark.');
  });

  test('no C++ files in a Python problem', () => {
    const issues = change((f) => { f['starter/a.h'] = ''; f['support/b.cpp'] = ''; f['stages/01/bench.cpp'] = 'BENCH("x") {}'; f['stages/01/tests/visible.cpp'] = 'TEST(a) {}'; });
    expect(issues).toContain('starter/a.h: A Python problem cannot contain C++ files.');
    expect(issues).toContain('support/b.cpp: A Python problem cannot contain C++ files.');
    expect(issues).toContain('stages/01/bench.cpp: Python problems have no benchmark.');
    expect(issues).toContain('stages/01/tests/visible.cpp: A Python problem cannot contain C++ files.');
  });

  test('no Python files in a C++ problem', () => {
    const issues = change((f) => { f['starter/a.py'] = ''; f['support/b.py'] = ''; f['stages/01/tests/hidden.py'] = ''; }, dummyFiles());
    for (const path of ['starter/a.py', 'support/b.py', 'stages/01/tests/hidden.py'])
      expect(issues).toContain(`${path}: A C++ problem cannot contain Python files. For a Python problem, add "language": "python"`);
  });

  test.each([
    ['class.py', 'is a keyword of Python'], ['json.py', 'is a module of the standard library'], ['numpy.py', 'is a package'],
    ['qdp_test.py', 'is reserved for the test program'], ['2nd.py', 'not a valid module name'], ['my-file.py', 'not a valid module name'],
    ['notes.txt', 'Only Python files'], ['import/a.py', 'is a keyword of Python'],
  ])('rejects the name %s in both folders', (name, message) => {
    expect(change((f) => { f[`support/${name}`] = ''; })).toContain(message);
    expect(change((f) => {
      f[`starter/${name}`] = '';
      for (const stage of ['01', '02']) f[`stages/${stage}/solution/${name}`] = '';
    })).toContain(message);
  });

  test('accepts other names', () => {
    for (const name of ['match', '_x1', 'Json', 'pandas_helpers']) expect(moduleNameIssue(name)).toBe('');
    expect(change((f) => { f['support/tools/deep.py'] = ''; })).toBe('');
  });

  test('the same name in starter/ and support/', () => {
    expect(change((f) => { f['support/basket.py'] = ''; })).toContain('support/basket.py: The name "basket" is also used by starter/basket.py.');
    expect(change((f) => { f['support/fruit/a.py'] = ''; })).toContain('is also used by starter/fruit.py');
  });

  test('tests: names, parameters and async', () => {
    const tests = (code: string) => change((f) => { f['stages/01/tests/visible.py'] = code; });
    expect(tests('def helper():\n    pass\n')).toContain('stages/01/tests/visible.py: There is no test in this file.');
    expect(tests('class A:\n    def test_a(self):\n        pass\n')).toContain('There is no test in this file.');
    expect(tests('def test_a():\n    pass\ndef test_a():\n    pass\n')).toContain('The test name "test_a" is already used');
    expect(tests('def test_secret_stones(): pass\n')).toContain('stages/01/tests/hidden.py: The test name "test_secret_stones" is already used in tests/visible.py.');
    for (const parameters of ['x', 'x=1', '*, text=")"', '\n    x,  # why\n'])
      expect(tests(`def test_a(${parameters}):\n    pass\n`)).toContain('The test "test_a" has parameters.');
    for (const parameters of ['', ' ', '\n  # none\n']) expect(tests(`def test_a(${parameters}) -> None:\n    pass\n`)).toBe('');
    expect(tests('async def test_a():\n    pass\n')).toContain('The test "test_a" is async.');
  });

  const code = `"""
def test_in_a_string():
"""
import x

VALUE = 1  # def test_comment():

@x.mark
def test_one():
    text = """
def test_no(): }
"""
    # a comment

    check(x(
        1,
)
    )

def helper(): pass
def test_two(): check(1)

if x:
    def test_three():
        pass
# end
`;

  test('test names ignore strings, comments and everything that is not at the top level', () => {
    expect(testNames(code, 'python')).toEqual(['test_one', 'test_two']);
  });

  test('test files are split without losing code', () => {
    const [one, two, ...rest] = splitTests(code, 'python');
    expect(rest).toEqual([]);
    expect(one!.code.endsWith('    )')).toBe(true);
    expect(two!.code).toMatch(/^def helper\(\): pass\ndef test_two\(\)[\s\S]*# end$/);
    expect(`${one!.code}\n\n${two!.code}\n`).toBe(code);
  });

  test('the body of a test is shown without its indentation', () => {
    expect(pythonTestBody(code, 'test_two')).toBe('check(1)');
    expect(pythonTestBody('def test_a():  # why\n    if x:\n        y()\n\n    z()\n\n\nVALUE = 1\n', 'test_a')).toBe('if x:\n    y()\n\nz()');
  });
});
