import { describe, expect, test } from 'vitest';
import { defaultDataDir } from '../../server/paths.ts';
import { parseProblem, splitTests, testNames } from '../../server/problems/format.ts';
import { readZip, ZIP_LIMITS } from '../../server/problems/zip.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { writeZip, zipFiles, type ZipEntry } from '../dummy/zip-writer.ts';

type Files = Record<string, string>;
const issuesOf = (files: Files): string[] =>
  parseProblem(new Map(Object.entries(files))).issues.map((i) => `${i.path}: ${i.message}`);
const change = (edit: (files: Files) => void): string[] => {
  const files = dummyFiles();
  edit(files);
  return issuesOf(files);
};
const manifest = (edit: (m: Record<string, any>) => void): string[] => change((f) => {
  const m = dummyManifest();
  edit(m);
  f['problem.json'] = JSON.stringify(m);
});

test('tests never point at the real data folder', () => {
  expect(defaultDataDir()).toContain('quantdevprep-test-default');
});

describe('zip', () => {
  const read = async (entries: ZipEntry[]) => {
    const { files, issues } = await readZip(writeZip(entries));
    return { names: [...files.keys()], issues: issues.map((i) => i.message).join('\n') };
  };

  test('accepts one wrapping folder and ignores macOS files', async () => {
    const entries = Object.entries(dummyFiles()).map(([name, data]) => ({ name: `any name/${name}`, data }));
    const r = await read([
      { name: 'any name/', data: '', mode: 0o040755 }, ...entries,
      { name: '__MACOSX/any name/._problem.json', data: 'x' }, { name: 'any name/.DS_Store', data: '\0' },
    ]);
    expect(r.issues).toBe('');
    expect(r.names.sort()).toEqual(Object.keys(dummyFiles()).sort());
  });

  test('two wrapping folders are not accepted', async () => {
    const { files } = await readZip(zipFiles(dummyFiles(), 'a/b/'));
    expect(parseProblem(files).issues[0]!.message).toContain('only one wrapping folder');
  });

  test.each([
    ['/etc/passwd', 'Absolute paths'], ['C:/x', 'Absolute paths'], ['a/../../x', '".."'], ['..', '".."'],
    ['a\\..\\x', 'Backslashes'], ['a//x', 'simplest form'], ['a\nb', 'Control characters'],
  ])('rejects the path %j', async (name, message) => {
    const r = await read([{ name, data: 'x' }, { name: 'ok', data: 'x' }]);
    expect(r.names).toEqual(['ok']);
    expect(r.issues).toContain(message);
  });

  test('rejects links, devices, duplicates and binary files, all at once', async () => {
    const r = await read([
      { name: 'link', data: '/etc/passwd', mode: 0o120777 }, { name: 'device', data: '', mode: 0o020666 },
      { name: 'a.h', data: '' }, { name: 'A.h', data: '' }, { name: 'a.h', data: '' },
      { name: 'binary', data: Buffer.from([0xff, 0xfe]) }, { name: 'nul', data: 'a\0b' },
    ]);
    expect(r.issues.split('\n')).toEqual([
      'Symbolic links are not allowed.', 'Only normal files and folders are allowed.',
      'The name differs from "a.h" only in upper and lower case.', 'This file is in the zip twice.',
      'This is not a UTF-8 text file.', 'This is not a UTF-8 text file.',
    ]);
  });

  test('rejects oversized and broken archives', async () => {
    const message = async (data: Buffer) => (await readZip(data)).issues[0]!.message;
    expect(await message(Buffer.alloc(ZIP_LIMITS.archiveBytes + 1))).toContain('larger than 20 MB');
    expect(await message(Buffer.from('hello'))).toContain('not a readable zip');
    expect(await message(writeZip(Array.from({ length: 2001 }, (_, i) => ({ name: `${i}`, data: '' }))))).toContain('more than 2000');
    expect(await message(writeZip([{ name: 'bomb', data: Buffer.alloc(51 * 1024 * 1024), deflate: true }]))).toContain('50 MB in total');
    // A file that lies about its size is stopped while reading.
    expect(await message(writeZip([{ name: 'liar', data: 'x'.repeat(100), deflate: true, declaredSize: 5 }]))).toContain('damaged');
  });
});

describe('format', () => {
  test('the dummy problem is valid', () => {
    const { problem, issues } = parseProblem(new Map(Object.entries(dummyFiles())));
    expect(issues).toEqual([]);
    expect(problem!.stages.map((s) => [s.title, s.hints.length, s.bench !== undefined, s.hiddenTests !== undefined]))
      .toEqual([['Add two numbers', 2, false, true], ['Add a list of numbers', 0, true, true]]);
    expect(Object.keys(problem!.stages[0]!.solution)).toEqual(['include/add.h', 'src/add.cpp']);
  });

  test('reports many mistakes at once', () => {
    const found = change((f) => {
      f['problem.json'] = JSON.stringify({ ...dummyManifest(), id: 'Bad Id', formatVersion: 2, extra: 1 });
      delete f['stages/02/description.md'];
      delete f['stages/01/solution/src/add.cpp'];
      f['stages/01/tests/visble.cpp'] = '';
    });
    expect(found.map((i) => i.slice(0, 60))).toEqual([
      expect.stringContaining('Unknown field "extra"'), expect.stringContaining('"formatVersion"'), expect.stringContaining('"id"'),
      expect.stringContaining('stages/01/solution/src/add.cpp'), expect.stringContaining('stages/02/description.md'),
      expect.stringContaining('stages/01/tests/visble.cpp'),
    ]);
  });

  const cases: [string, string[], string][] = [
    ['no problem.json', change((f) => { delete f['problem.json']; }), 'problem.json: This file is missing.'],
    ['broken JSON', change((f) => { f['problem.json'] = '{'; }), 'not valid JSON'],
    ['id as a path', manifest((m) => { m.id = '../x'; }), '"id" must be a slug'],
    ['empty title', manifest((m) => { m.title = ' '; }), '"title" must be'],
    ['empty description', manifest((m) => { m.description = ' '; }), '"description" must be Markdown'],
    ['description is not text', manifest((m) => { m.description = ['x']; }), '"description" must be Markdown'],
    ['check is not a boolean', manifest((m) => { m.checks.asan = 'yes'; }), '"checks.asan" must be true or false'],
    ['read-only file missing', manifest((m) => { m.readOnly = ['toString']; }), 'starter/toString does not exist'],
    ['nothing editable', manifest((m) => { m.readOnly = ['include/types.h', 'include/add.h', 'src/add.cpp']; }), 'nothing to edit'],
    ['single with several files', manifest((m) => { m.mode = 'single'; }), 'exactly one starter file'],
    ['more stages than folders', manifest((m) => { m.stages.push({ title: 'x' }); }), 'stages/03/description.md: This file is missing.'],
    ['more folders than stages', manifest((m) => { m.stages.pop(); }), 'stages/02/: This folder does not match'],
    ['benchmark on without one', change((f) => { delete f['stages/02/bench.cpp']; }), 'no stage has a bench.cpp'],
    ['benchmark off with one', manifest((m) => { m.checks.benchmark = false; }), '"checks.benchmark" is false'],
    ['two benchmarks', change((f) => { f['stages/02/bench.cpp'] += 'BENCH("x") {}'; }), 'exactly one BENCH'],
    ['no tests', change((f) => { f['stages/01/tests/visible.cpp'] = '// TEST(a) {}'; }), 'There is no TEST(name)'],
    ['test name used twice', change((f) => { f['stages/01/tests/hidden.cpp'] = 'TEST(adds_zero) {}'; }), 'already used in tests/visible.cpp'],
    ['gap in the hints', change((f) => { f['stages/01/hints/4.md'] = 'x'; }), 'but 3.md is missing'],
    ['read-only file in a solution', change((f) => { f['stages/01/solution/include/types.h'] = ''; }), 'is read-only, so'],
    ['new file in a solution', change((f) => { f['stages/01/solution/src/new.cpp'] = ''; }), 'Users cannot add files'],
    ['source file in support', change((f) => { f['support/a.cpp'] = ''; }), 'Only header files'],
    ['name like an option', change((f) => { f['starter/-o.cpp'] = ''; }), 'start them with a letter'],
    ['reserved header', change((f) => { f['support/test.h'] = ''; }), 'reserved for the headers'],
    ['reserved folder', change((f) => { f['starter/tests/a.cpp'] = ''; }), 'are reserved in the project'],
  ];
  test.each(cases)('%s', (_, found, message) => {
    expect(found.join('\n')).toContain(message);
  });

  test('the description is optional', () => {
    const files = dummyFiles();
    const parse = () => parseProblem(new Map(Object.entries(files)));
    expect(parse().problem!.manifest.description).toContain('adds numbers');
    const { description: _, ...rest } = dummyManifest();
    files['problem.json'] = JSON.stringify(rest);
    expect(parse().issues).toEqual([]);
    expect(parse().problem!.manifest).not.toHaveProperty('description');
  });

  test('test files are split without losing code', () => {
    const code = '#include "test.h"\n\nTEST(a) {\n    f("}"); // }\n    if (x) { g(\'{\'); }\n}\n\nstatic int helper() { return 1\'000; }\nTEST(b) {}\n// end\n';
    expect(splitTests(code, 'cpp')).toEqual([
      { name: 'a', code: '#include "test.h"\n\nTEST(a) {\n    f("}"); // }\n    if (x) { g(\'{\'); }\n}' },
      { name: 'b', code: 'static int helper() { return 1\'000; }\nTEST(b) {}\n// end' },
    ]);
  });

  test('test names ignore comments and strings', () => {
    expect(testNames('TEST(a) {}\n// TEST(b)\n/* TEST(c) */ const char* s = "TEST(d) // ";\nTEST( e ) {}', 'cpp')).toEqual(['a', 'e']);
  });
});
