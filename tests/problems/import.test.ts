import { mkdtemp, readdir, readFile, rename, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterAll, beforeAll, describe, expect, test } from 'vitest';
import { openDatabase } from '../../server/db.ts';
import { parseProblem } from '../../server/problems/format.ts';
import { ImportJob, type ImportState } from '../../server/problems/import.ts';
import { ProblemStore } from '../../server/problems/store.ts';
import { JobQueue } from '../../server/runner/queue.ts';
import { detectToolchain, type ToolchainResult } from '../../server/runner/toolchain.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { pythonFiles, pythonManifest } from '../dummy/python-problem.ts';
import { addSubmission } from '../helpers.ts';
import { findPython, python } from '../python.ts';
import { zipFiles } from '../dummy/zip-writer.ts';

let toolchain: ToolchainResult;
const folders: string[] = [];
beforeAll(async () => { toolchain = await detectToolchain(); });
afterAll(async () => { for (const f of folders) await rm(f, { recursive: true, force: true }); });

async function setup() {
  const dataDir = await mkdtemp(join(tmpdir(), 'quantdevprep-data-'));
  folders.push(dataDir);
  const db = openDatabase(dataDir);
  const store = new ProblemStore(dataDir, db);
  await store.open();
  const states: ImportState[] = [];
  const begin = (compiler = toolchain) => {
    const job = new ImportJob({ store, queue: new JobQueue(), toolchain: compiler, python: findPython });
    job.subscribe((s) => states.push(s));
    return job;
  };
  return { dataDir, db, store, states, begin };
}

const zipWith = (edit: (files: Record<string, string>) => void = () => {}): Buffer => {
  const files = dummyFiles();
  edit(files);
  return zipFiles(files, 'wrapper/');
};
const titled = (title: string): Buffer =>
  zipWith((f) => { f['problem.json'] = JSON.stringify({ ...dummyManifest(), title }); });

describe.concurrent('import', () => {
  test('a new data folder is empty', async () => {
    const { store, db } = await setup();
    expect(await store.list('problems')).toEqual({ problems: [], errors: [] });
    expect(await store.list('drafts')).toEqual({ problems: [], errors: [] });
    for (const table of ['progress', 'code', 'hints', 'notes', 'submissions', 'activity'])
      expect(db.prepare(`SELECT count(*) AS n FROM ${table}`).get()).toEqual({ n: 0 });
  });

  test('an invalid zip runs nothing and saves nothing', async () => {
    const { store, states, begin } = await setup();
    const state = await begin().start(zipWith((f) => { delete f['stages/01/description.md']; }));
    expect(state).toEqual({ step: 'invalid', issues: [{ path: 'stages/01/description.md', message: 'This file is missing.' }] });
    expect(states.map((s) => s.step)).toEqual(['invalid']);
    expect((await store.list('drafts')).problems).toEqual([]);
  });

  test('import, publish, then replace: user data stays', async () => {
    const { dataDir, db, store, states, begin } = await setup();
    expect(await begin().start(zipWith())).toMatchObject({ step: 'ready', id: 'dummy-add' });
    const steps = states.flatMap((s) => (s.step === 'verifying' && s.progress ? [s.progress.stage] : []));
    expect(new Set(steps)).toEqual(new Set([1, 2]));

    // A draft is not published on its own.
    expect(store.has('problems', 'dummy-add')).toBe(false);
    expect((await store.load('drafts', 'dummy-add'))!.verification.stages).toEqual([
      { visibleTests: ['adds_small_numbers', 'adds_zero'], hiddenTests: ['adds_negative_numbers'] },
      { visibleTests: ['adds_a_list'], hiddenTests: ['empty_list_is_zero'] },
    ]);
    expect(db.prepare('SELECT kind, problem_title FROM activity').all()).toEqual([{ kind: 'draft', problem_title: 'Dummy Add' }]);
    await store.publish('dummy-add');
    expect((await store.list('problems')).problems.map((p) => p.manifest.title)).toEqual(['Dummy Add']);
    expect(store.has('drafts', 'dummy-add')).toBe(false);

    db.exec(`
      INSERT INTO progress VALUES ('dummy-add', 1, 'now');
      INSERT INTO code VALUES ('dummy-add', 'src/add.cpp', 'my code', 'now');
      INSERT INTO notes VALUES ('dummy-add', 'my notes', '{}', 'now');
      INSERT INTO submissions (problem_id, problem_title, stage, stage_title, created_at, outcome, tests_passed, tests_total, files, result)
        VALUES ('dummy-add', 'Dummy Add', 1, 'Add two numbers', 'now', 'passed', 3, 3, '{"src/add.cpp":"old"}', '{}');`);
    const userData = () => ['progress', 'code', 'notes', 'submissions'].map((t) => db.prepare(`SELECT * FROM ${t}`).all());
    const before = userData();
    const title = async () => (await store.load('problems', 'dummy-add'))!.manifest.title;

    const cancelled = begin();
    expect(await cancelled.start(titled('Version 2'))).toEqual(
      { step: 'exists', id: 'dummy-add', title: 'Version 2', published: 'Dummy Add', bundled: false, draft: null });
    expect(await cancelled.decide('cancel')).toEqual({ step: 'cancelled' });
    expect(await cancelled.decide('replace')).toMatchObject({ step: 'error' });
    expect(store.has('drafts', 'dummy-add')).toBe(false);

    const replacing = begin();
    await replacing.start(titled('Version 2'));
    expect(await replacing.decide('replace')).toMatchObject({ step: 'ready' });
    expect(await title()).toBe('Dummy Add'); // only publishing replaces it
    await store.publish('dummy-add');
    expect(await title()).toBe('Version 2');
    expect(userData()).toEqual(before);
    expect(await readdir(join(dataDir, 'replaced'))).toEqual([]);
    expect(await readdir(join(dataDir, 'staging'))).toEqual([]);
  });

  test.each([
    ['a wrong solution', 'stages/02/solution/src/add.cpp', (s: string) => s.replace('sum = 0', 'sum = 1'), 2, 'tests did not pass: adds_a_list', 'expected 6'],
    ['a solution that does not compile', 'stages/01/solution/src/add.cpp', (s: string) => s.replace('a + b', 'a + c'), 1, 'does not compile', 'src/add.cpp:4'],
    ['undefined behaviour', 'stages/01/solution/src/add.cpp', (s: string) => s.replace('return a + b;', 'volatile int x = 2147483647; x = x + 1; return a + b;'), 1, 'UBSan found a problem', 'runtime error'],
    ['a broken benchmark', 'stages/02/bench.cpp', (s: string) => s.replace('bench.run', 'std::abort(); bench.run'), 2, 'The benchmark failed', 'Benchmark: failed'],
  ])('%s cannot be published', async (_, path, edit, stage, reason, output) => {
    const { store, begin } = await setup();
    const state = await begin().start(zipWith((f) => { f[path] = edit(f[path]!); }));
    expect(state).toMatchObject({ step: 'failed', failure: { stage, reason: expect.stringContaining(reason), output: expect.stringContaining(output) } });
    expect(store.has('drafts', 'dummy-add')).toBe(false);
    await expect(store.publish('dummy-add')).rejects.toThrow('no draft');
  });

  test('without a compiler the import says so', async () => {
    const { begin } = await setup();
    expect(await begin({ ok: false, message: 'No C++ compiler' }).start(zipWith())).toEqual({ step: 'error', message: 'No C++ compiler' });
  });

  test('the example in the documentation works', async () => {
    const { store, begin } = await setup();
    const doc = await readFile(new URL('../../docs/problem-format.md', import.meta.url), 'utf8');
    const example = Object.fromEntries([...doc.matchAll(/^#### `(.+)`\n\n(`{3,})\w*\n([\s\S]*?)\n\2$/gm)].map((m) => [m[1]!, `${m[3]}\n`]));
    expect(Object.keys(example)).toHaveLength(16);
    expect(await begin().start(zipFiles(example))).toMatchObject({ step: 'ready', id: 'example-counter' });
    expect((await store.load('drafts', 'example-counter'))!.stages).toHaveLength(2);
  });
});

test('an interrupted publish is undone, and changed folders are reported', async () => {
  const { dataDir, db, store } = await setup();
  const { parseProblem } = await import('../../server/problems/format.ts');
  const files = new Map(Object.entries(dummyFiles()));
  await store.saveDraft(parseProblem(files).problem!, files, { verifiedAt: '', compiler: '', notChecked: [], stages: [] });
  await store.publish('dummy-add');
  // As if the app had stopped between the two renames.
  await rename(join(dataDir, 'problems/dummy-add'), join(dataDir, 'replaced/dummy-add'));
  await new ProblemStore(dataDir, db).open();
  expect((await store.list('problems')).problems).toHaveLength(1);

  await writeFile(join(dataDir, 'problems/dummy-add/stages/01/description.md'), '');
  const { problems, errors } = await store.list('problems');
  expect(problems).toEqual([]);
  expect(errors[0]).toContain('stages/01/description.md: This file is empty.');
  await expect(store.load('problems', '../dummy-add')).rejects.toThrow('Invalid problem id');
});

test('opening the database again keeps its data', async () => {
  const { dataDir, db } = await setup();
  db.prepare("INSERT INTO notes VALUES ('x', 'text', '{}', 'now')").run();
  db.close();
  expect(openDatabase(dataDir).prepare('SELECT text FROM notes').get()).toEqual({ text: 'text' });
});

test.skipIf(!python)('a Python problem is verified with Python only', async () => {
  const { store, states, begin } = await setup();
  expect(await begin({ ok: false, message: 'No C++ compiler' }).start(zipFiles(pythonFiles()))).toMatchObject({ step: 'ready', id: 'dummy-basket', notChecked: [] });
  expect(states.find((s) => s.step === 'verifying')).toMatchObject({ language: 'python' });
  expect((await store.load('drafts', 'dummy-basket'))!.verification).toMatchObject({
    compiler: expect.stringContaining('Python 3.'), stages: [{ visibleTests: ['test_counts_fruit', 'test_empty'], hiddenTests: ['test_secret_stones'] }, { visibleTests: ['test_total'], hiddenTests: [] }],
  });
  const wrong = { ...pythonFiles(), 'stages/02/solution/basket.py': 'def total(prices)\n    return 0\n' };
  expect(await begin().start(zipFiles({ ...wrong, 'problem.json': JSON.stringify({ ...pythonManifest(), id: 'wrong' }) })))
    .toMatchObject({ step: 'failed', failure: { stage: 2, reason: 'The model solution has a syntax error.', output: expect.stringContaining('basket.py:1') } });
});

test('without Python, only Python problems cannot be imported', async () => {
  const { store } = await setup();
  const services = { store, queue: new JobQueue(), toolchain, python: () => Promise.resolve({ ok: false as const, message: 'Run npm run setup-python' }) };
  expect(await new ImportJob(services).start(zipFiles(pythonFiles()))).toEqual({ step: 'error', message: 'Run npm run setup-python' });
  expect(await new ImportJob(services).start(zipWith())).toMatchObject({ step: 'ready' });
});

test('an id never changes its language', async () => {
  const { db, store, begin } = await setup();
  const python = zipFiles({ ...pythonFiles(), 'problem.json': JSON.stringify({ ...pythonManifest(), id: 'dummy-add' }) });
  const { problem } = parseProblem(new Map(Object.entries(dummyFiles())));
  await store.saveDraft(problem!, new Map(Object.entries(dummyFiles())), { verifiedAt: '', compiler: '', notChecked: [], stages: [] });
  const rejected = { step: 'invalid', issues: [{ path: 'problem.json', message: expect.stringContaining('already belongs to a C++ problem') }] };
  expect(await begin().start(python)).toMatchObject(rejected);
  await store.publish('dummy-add');
  expect(await begin().start(python)).toMatchObject(rejected);
  // Old submissions keep the id, even without the problem.
  addSubmission(db);
  await rm(join(store.dataDir, 'problems/dummy-add'), { recursive: true });
  expect(await begin().start(python)).toMatchObject(rejected);
});
