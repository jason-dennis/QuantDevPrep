import { afterEach, beforeEach, describe, expect, test } from 'vitest';
import type { DraftReview, ProblemList } from '../../server/api-types.ts';
import { testServer } from '../helpers.ts';

let server: Awaited<ReturnType<typeof testServer>>;
beforeEach(async () => { server = await testServer(Promise.resolve({ ok: false, message: 'No C++ compiler' })); });
afterEach(() => server.close());

const request = (method: 'GET' | 'POST' | 'DELETE', url: string, headers: Record<string, string> = {}, payload?: object | Buffer) =>
  server.app.inject({ method, url, headers: { host: `localhost:${server.port}`, ...headers }, ...(payload ? { payload } : {}) });

describe('only this app may talk to the server', () => {
  const zip = { 'content-type': 'application/zip' };
  test.each([
    ['another website', { origin: 'https://evil.example' }], ['a sandboxed page', { origin: 'null' }],
    ['another local port', { origin: 'http://localhost:3000' }], ['DNS rebinding', { host: 'evil.example' }],
    ['a rebinding host with our port', { host: 'evil.example:4747' }], ['no port', { host: 'localhost' }],
  ])('rejects %s', async (_, headers) => {
    for (const [method, url] of [['POST', '/api/imports'], ['GET', '/api/problems'], ['GET', '/']] as const)
      expect((await request(method, url, { ...zip, ...headers }, method === 'POST' ? Buffer.from('x') : undefined)).statusCode).toBe(403);
  });

  test('accepts its own pages', async () => {
    for (const host of [`localhost:${server.port}`, `127.0.0.1:${server.port}`])
      expect((await request('GET', '/api/problems', { host, origin: `http://${host}` })).statusCode).toBe(200);
  });

  test('a form post cannot start an import', async () => {
    expect((await request('POST', '/api/imports', { 'content-type': 'text/plain' }, Buffer.from('x'))).statusCode).toBe(415);
  });
});

test('starts empty', async () => {
  expect((await request('GET', '/api/problems')).json()).toEqual({ problems: [], errors: [] });
});

test('the list shows status, progress and drafts, and no content', async () => {
  for (const id of ['a', 'b', 'c', 'd']) {
    await server.addDraft({ id, title: id.toUpperCase() });
    if (id !== 'd') await server.store.publish(id);
  }
  server.db.exec(`INSERT INTO progress VALUES ('a', 9, 'now'), ('b', 0, 'now');
    INSERT INTO submissions (problem_id, problem_title, stage, stage_title, created_at, outcome, tests_passed, tests_total, files, result)
    VALUES ('a', 'A', 1, 's', '2026-12-20T10:00:00.000Z', 'passed', 1, 1, '{}', '{}'), ('a', 'A', 2, 's', '2026-12-21T10:00:00.000Z', 'passed', 1, 1, '{}', '{}')`);
  const response = await request('GET', '/api/problems');
  expect(response.json<ProblemList>().problems.map((p) => [p.id, p.status, p.stagesPassed, p.lastAttempt])).toEqual([
    ['a', 'Solved', 2, '2026-12-21T10:00:00.000Z'], ['b', 'In progress', 0, null], ['c', 'Not started', 0, null], ['d', 'Draft', 0, null],
  ]);
  expect(response.body).not.toContain('TEST(');
});

test('only drafts can be reviewed, because a review shows the solutions', async () => {
  await server.addDraft({});
  const review = (await request('GET', '/api/drafts/dummy-add')).json<DraftReview>();
  expect(review.manifest.description).toContain('adds numbers');
  expect(review.stages[0]!.tests.map((t) => [t.name, t.visible])).toEqual([['adds_small_numbers', true], ['adds_zero', true], ['adds_negative_numbers', false]]);
  expect(review.stages[1]!.bench).toContain('BENCH(');
  expect(review.starter.map((f) => [f.path, f.readOnly])).toEqual([['include/add.h', false], ['include/types.h', true], ['src/add.cpp', false]]);
  expect(review.replacesPublished).toBe(false);

  expect((await request('POST', '/api/drafts/dummy-add/publish')).statusCode).toBe(200);
  expect((await request('GET', '/api/drafts/dummy-add')).statusCode).toBe(404);
  expect((await request('POST', '/api/drafts/dummy-add/publish')).statusCode).toBe(404);
});

test('discarding a draft keeps the published version', async () => {
  await server.addDraft({});
  await server.store.publish('dummy-add');
  await server.addDraft({ title: 'New' });
  expect((await request('GET', '/api/drafts/dummy-add')).json<DraftReview>().replacesPublished).toBe(true);
  expect((await request('DELETE', '/api/drafts/dummy-add')).statusCode).toBe(200);
  expect((await request('GET', '/api/problems')).json<ProblemList>().problems.map((p) => [p.title, p.status])).toEqual([['Dummy Add', 'Not started']]);
});

test('ids cannot be paths, and unknown imports are reported', async () => {
  expect((await request('GET', '/api/drafts/..%2Fproblems')).statusCode).toBe(400);
  expect((await request('DELETE', '/api/drafts/..%2F..%2Fx')).statusCode).toBe(400);
  expect((await request('GET', '/api/imports/nope/events')).statusCode).toBe(404);
  expect((await request('POST', '/api/imports', { 'content-type': 'application/zip' }, Buffer.alloc(21 * 1024 * 1024))).json()).toEqual({ message: 'The file is too large.' });
});
