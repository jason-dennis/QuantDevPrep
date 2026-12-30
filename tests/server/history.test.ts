import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, expect, test } from 'vitest';
import type { Dashboard, SubmissionDetail, SubmissionRow } from '../../server/api-types.ts';
import { openDatabase } from '../../server/db.ts';
import type { RunTest } from '../../server/workspace/view.ts';
import { addSubmission, testServer } from '../helpers.ts';

let server: Awaited<ReturnType<typeof testServer>>;
beforeEach(async () => { server = await testServer(Promise.resolve({ ok: false, message: 'none' })); });
afterEach(() => server.close());

const get = async <T>(url: string): Promise<T> =>
  (await server.app.inject({ method: 'GET', url, headers: { host: `localhost:${server.port}` } })).json<T>();
const publish = async (id: string, title: string, category: string) => {
  await server.addDraft({ id, title, category });
  await server.store.publish(id);
};
const work = (id: string, passed: number, time: string) =>
  server.db.prepare('INSERT INTO progress (problem_id, stages_passed, updated_at) VALUES (?, ?, ?)').run(id, passed, time);
const testNamed = (name: string, status: RunTest['status']): RunTest =>
  ({ name, hidden: false, status, ms: 1, message: '', failures: [], source: '', output: '' });
const report = { title: 'heap-use-after-free', file: '', line: 0, tests: ['a'], text: '' };

test('an unused app has an empty history and dashboard', async () => {
  expect(await get('/api/submissions')).toEqual([]);
  expect(await get('/api/dashboard')).toEqual({ next: null, submissions: [], categories: [], activity: [] });
});

test('the history names the result of every submission', async () => {
  const { db } = server;
  addSubmission(db, { bench: { status: 'ok', message: '', metrics: { description: 'x', operations: 1, batch: 1, p50Ns: 96, p99Ns: 388, opsPerSecond: 1e6 } } });
  addSubmission(db, { passed: false, tests: [testNamed('a', 'failed'), testNamed('b', 'passed')] });
  addSubmission(db, { passed: false, tests: [testNamed('a', 'crashed')], sanitizers: { asan: { status: 'errors', message: '', reports: [report] } } });
  addSubmission(db, { passed: false, sanitizers: { tsan: { status: 'incomplete', message: '', reports: [] } } });
  const skipped = { status: 'not_run' as const, message: '', reports: [] };
  addSubmission(db, {
    passed: false, tests: [], sanitizers: { asan: skipped, ubsan: skipped, tsan: skipped },
    compile: { ok: false, command: 'c++', ms: 1, diagnostics: [
      { kind: 'error', file: 'src/add.cpp', line: 4, column: 1, message: 'bad', detail: '' }, { kind: 'warning', file: '', line: 0, column: 0, message: 'w', detail: '' },
    ] },
  });
  const rows = await get<SubmissionRow[]>('/api/submissions');
  expect(rows.map((r) => [r.id, r.result, r.built, r.passed, r.total])).toEqual([
    [5, 'Compile error', false, 0, 3], [4, 'Sanitizer error', true, 1, 1], [3, 'Sanitizer error', true, 0, 1], [2, 'Tests failed', true, 1, 2], [1, 'Passed', true, 1, 1],
  ]);
  expect(rows[2]!.sanitizers).toEqual({ asan: { status: 'errors', errors: 1 }, ubsan: { status: 'clean', errors: 0 }, tsan: { status: 'clean', errors: 0 } });
  expect(rows[4]).toMatchObject({ p50Ns: 96, p99Ns: 388 });
  // The list stays small, however much code was submitted.
  expect(rows[0]).not.toHaveProperty('files');

  expect(await get<SubmissionDetail>('/api/submissions/5')).toMatchObject({ files: [{ path: 'src/add.cpp', content: '// code\n' }], errors: [{ message: 'bad' }], failedTests: [] });
  expect(await get<SubmissionDetail>('/api/submissions/3')).toMatchObject({ failedTests: [{ name: 'a', status: 'crashed' }], reports: { asan: { reports: [{ title: 'heap-use-after-free' }] } } });
  expect(await get('/api/submissions/6')).toEqual({ message: 'There is no submission with this number.' });
  expect(await get('/api/submissions/x')).toHaveProperty('message');
});

test('old submissions stay as they were when the problem is replaced', async () => {
  await publish('dummy-add', 'Dummy Add', 'A');
  addSubmission(server.db, { files: { 'src/old.cpp': 'old' } });
  const before = await get('/api/submissions/1');
  await publish('dummy-add', 'New title', 'B');
  expect(await get('/api/submissions/1')).toEqual(before);
});

test('the dashboard sums up published problems', async () => {
  await publish('one', 'One', 'Beta');
  await publish('two', 'Two', 'Beta');
  await publish('three', 'Three', 'Alpha');
  await server.addDraft({ id: 'draft', title: 'Later', category: 'Gamma' });
  work('one', 2, '2026-01-05T00:00:00.000Z');
  expect((await get<Dashboard>('/api/dashboard')).next).toBeNull(); // only a solved problem
  work('two', 1, '2026-01-02T00:00:00.000Z');
  work('three', 0, '2026-01-03T00:00:00.000Z');
  const { next, categories, activity } = await get<Dashboard>('/api/dashboard');
  expect(next).toEqual({ id: 'three', title: 'Three', stage: 1, stages: 2, stageTitle: 'Add two numbers', last: null });
  expect(categories).toEqual([{ name: 'Alpha', total: 1, solved: 0, inProgress: 1 }, { name: 'Beta', total: 2, solved: 1, inProgress: 1 }]);
  expect(activity[0]).toMatchObject({ kind: 'draft', title: 'Later' });

  // Editing and submitting count as work.
  server.db.prepare("INSERT INTO code VALUES ('two', 'src/add.cpp', '', '2026-01-04T00:00:00.000Z')").run();
  expect((await get<Dashboard>('/api/dashboard')).next).toMatchObject({ id: 'two', stage: 2, stageTitle: 'Add a list of numbers' });
  for (let i = 0; i < 12; i++) addSubmission(server.db, { id: 'three', title: 'Three' });
  const later = await get<Dashboard>('/api/dashboard');
  expect(later.next).toMatchObject({ id: 'three', last: { id: 12, result: 'Passed' } });
  expect(later.submissions.map((s) => s.id)).toEqual([12, 11, 10, 9, 8, 7, 6, 5, 4]);
});

test('each language has a dashboard of its own', async () => {
  await publish('one', 'One', 'Shared');
  await server.addPythonDraft({ id: 'snake', title: 'Snake', category: 'Shared' });
  await server.store.publish('snake');
  work('one', 1, '2026-01-01T00:00:00.000Z');
  work('snake', 1, '2026-01-02T00:00:00.000Z');
  addSubmission(server.db, { id: 'one', title: 'One' });
  addSubmission(server.db, { id: 'snake', title: 'Snake', language: 'python' });
  for (const [language, title, id] of [['cpp', 'One', 1], ['python', 'Snake', 2]] as const) {
    const { next, submissions, categories, activity } = await get<Dashboard>(`/api/dashboard?language=${language}`);
    expect(next).toMatchObject({ title });
    expect(submissions.map((s) => [s.id, s.language])).toEqual([[id, language]]);
    expect(categories).toEqual([{ name: 'Shared', total: 1, solved: 0, inProgress: 1 }]);
    expect(activity.map((a) => a.title)).toEqual([title]);
  }
  expect((await get<SubmissionRow[]>('/api/submissions')).map((r) => [r.language, r.sanitizers === null])).toEqual([['python', true], ['cpp', false]]);
  expect(await get<SubmissionDetail>('/api/submissions/2')).toMatchObject({ language: 'python', reports: null, bench: null });
  expect(await get('/api/dashboard?language=java')).toHaveProperty('message');
});

test('a database from before Python keeps everything, as C++', async () => {
  const folder = await mkdtemp(join(tmpdir(), 'quantdevprep-old-'));
  try {
    const old = openDatabase(folder);
    addSubmission(old, { files: { 'a.cpp': 'mine' } });
    old.exec(`INSERT INTO notes VALUES ('dummy-add', 'My note', '{}', 'now'); INSERT INTO code VALUES ('dummy-add', 'a.cpp', 'mine', 'now');
      INSERT INTO activity (created_at, kind, problem_id, problem_title) VALUES ('now', 'solved', 'dummy-add', 'Dummy Add');
      ALTER TABLE submissions DROP COLUMN language; ALTER TABLE activity DROP COLUMN language;
      DROP TABLE challenge_code; DROP TABLE challenge_hints; DROP TABLE challenge_runs;
      DROP TABLE interviews; DROP TABLE interview_submissions; DROP TABLE quiz_boxes; DROP TABLE structure_tries; DROP TABLE probability; DROP TABLE maths_runs; PRAGMA user_version = 1`);
    const all = (db: typeof old) => Object.fromEntries(['submissions', 'activity', 'notes', 'code'].map((t) => [t, db.prepare(`SELECT * FROM ${t}`).all() as object[]]));
    const before = all(old);
    old.close();
    const now = openDatabase(folder);
    const added = (rows: object[]) => rows.map((r) => ({ ...r, language: 'cpp' }));
    expect(all(now)).toEqual({ ...before, submissions: added(before.submissions!), activity: added(before.activity!) });
    now.close();
  } finally {
    await rm(folder, { recursive: true, force: true });
  }
});
