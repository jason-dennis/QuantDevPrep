import { afterEach, beforeAll, beforeEach, describe, expect, test } from 'vitest';
import type { Dashboard, InterviewResult, InterviewView, ProblemList, RunState, SubmissionRow, WorkspaceView } from '../../server/api-types.ts';
import { detectToolchain, type ToolchainResult } from '../../server/runner/toolchain.ts';
import { dummyInterviews, SECRETS } from '../dummy/interviews.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { zipFiles } from '../dummy/zip-writer.ts';
import { testServer } from '../helpers.ts';

const MINUTE = 60_000;
const loaded = dummyInterviews(30);
const { problem } = loaded.interviews[0]!;
const solution = (stage: number) => problem.stages[stage - 1]!.solution;
const HIDDEN = ['has an operator', 'return a + b', 'Add a list of numbers', 'adds_negative_numbers'];

let toolchain: Promise<ToolchainResult>;
let server: Awaited<ReturnType<typeof testServer>>;
/** The clock of the server. Only the tests move it. */
let now: number;
beforeAll(() => { toolchain = detectToolchain(); });
beforeEach(async () => {
  now = Date.parse('2026-03-01T10:00:00.000Z');
  server = await testServer(toolchain, undefined, undefined, undefined, { interviews: loaded, clock: () => now });
});
afterEach(() => server.close());

const request = async (method: 'GET' | 'POST' | 'PUT', url: string, payload?: object) => {
  const response = await server.app.inject({ method, url, headers: { host: `localhost:${server.port}` }, ...(payload ? { payload } : {}) });
  return { status: response.statusCode, body: response.body, json: <T>() => response.json<T>() };
};
const get = async <T>(url: string) => (await request('GET', url)).json<T>();
const begin = (number = 1) => request('POST', `/api/interviews/${number}/start`);
const PROBLEM = '/api/problems/iv-secret-sum';
const submit = async (files: Record<string, string>) => (await request('POST', `${PROBLEM}/runs`, { kind: 'submit', files })).json<{ id: string }>().id;
const finished = async (id: string) => JSON.parse((await request('GET', `/api/runs/${id}/events`)).body.trim().split('\n\n').at(-1)!.slice(6)) as RunState;
const view = () => get<InterviewView>('/api/interviews/1');
const result = async (): Promise<InterviewResult> => {
  const v = await view();
  if (v.state !== 'done') throw new Error(v.state);
  return v.result;
};
/** Everything that a page could ask for. */
const everything = async () => (await Promise.all([
  '/api/interviews', '/api/interviews/running', '/api/interviews/last?language=cpp', '/api/problems', '/api/submissions', '/api/submissions/1', '/api/dashboard', '/api/dashboard?language=python',
].map((url) => request('GET', url)))).map((r) => r.body).join('\n');

describe('secrets', () => {
  test('before the start, only the number, language, minutes and stages are sent', async () => {
    expect(await get('/api/interviews')).toEqual({ errors: [], interviews: [
      { number: 1, language: 'cpp', minutes: 30, stages: 2, state: 'new', done: null },
      { number: 2, language: 'python', minutes: 30, stages: 2, state: 'new', done: null },
    ] });
    const direct = await Promise.all([request('GET', '/api/interviews/1'), request('GET', PROBLEM), request('GET', `${PROBLEM}/solution?stage=1`),
      request('POST', `${PROBLEM}/hints`, { stage: 1, count: 1 }), request('POST', `${PROBLEM}/runs`, { kind: 'run', files: {} }), request('PUT', `${PROBLEM}/code`, { files: {} }),
      request('POST', '/api/drafts/iv-secret-sum/publish'), request('PUT', '/api/interviews/1/reflection', { text: 'x' }), request('POST', '/api/interviews/1/give-up')]);
    expect(direct.map((r) => r.status)).toEqual([200, 404, 404, 404, 404, 404, 404, 409, 409]);
    const all = [await everything(), ...direct.map((r) => r.body)].join('\n');
    for (const text of [...SECRETS, ...HIDDEN]) expect(all).not.toContain(text);
  });

  test('importing a problem with the same id does not tell the title', async () => {
    const zip = await zipFiles({ ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), id: 'iv-secret-sum' }) });
    const response = await server.app.inject({ method: 'POST', url: '/api/imports', headers: { host: `localhost:${server.port}`, 'content-type': 'application/zip' }, payload: zip });
    const { body } = await request('GET', `/api/imports/${response.json<{ id: string }>().id}/events`);
    expect(body).toContain('is reserved');
    expect(body).not.toContain('Secret Sum');
  });

  test('while it runs, it is only in its own workspace, without hints and solution', async () => {
    expect((await begin()).status).toBe(200);
    const workspace = await request('GET', PROBLEM);
    expect(workspace.json<WorkspaceView>()).toMatchObject({ title: 'Secret Sum', category: 'Interview', hints: [], totalHints: 0, interview: { number: 1, remainingMs: 30 * MINUTE } });
    for (const text of HIDDEN) expect(workspace.body).not.toContain(text);
    expect((await request('GET', `${PROBLEM}/solution?stage=1`)).status).toBe(403);
    expect((await request('POST', `${PROBLEM}/hints`, { stage: 1, count: 1 })).status).toBe(403);
    await finished(await submit(solution(1)));
    const all = await everything();
    for (const text of SECRETS) expect(all).not.toContain(text);
  });

  test('afterwards, it is a normal problem', async () => {
    await begin();
    await finished(await submit(solution(1)));
    await request('POST', '/api/interviews/1/give-up');
    expect(await get<ProblemList>('/api/problems')).toMatchObject({ problems: [{ title: 'Secret Sum', category: 'Interview', stagesPassed: 1, status: 'In progress', upsolve: true }] });
    expect(await get<SubmissionRow[]>('/api/submissions')).toHaveLength(1);
    expect(await get<Dashboard>('/api/dashboard')).toMatchObject({ next: { title: 'Secret Sum' }, activity: [{ kind: 'stage_passed' }], categories: [{ name: 'Interview', total: 1 }] });
    expect((await request('GET', `${PROBLEM}/solution?stage=2`)).body).toContain('add_all');
    // The next stage stays locked until this one passes, and the other interview stays secret.
    expect((await result()).stages.map((s) => s.title)).toEqual(['Add two numbers', 'Add a list of numbers']);
    expect(await everything()).not.toContain('Fruit');

    // Solving it now removes the mark, but not the result.
    const before = await result();
    now += MINUTE;
    await finished(await submit(solution(2)));
    expect((await get<ProblemList>('/api/problems')).problems[0]).toMatchObject({ status: 'Solved', upsolve: false });
    expect(await result()).toEqual(before);
  });
});

describe('time', () => {
  test('the result has the minutes and submissions of each stage', async () => {
    await begin();
    now += 2 * MINUTE;
    await finished(await submit({}));
    now += 3 * MINUTE;
    await finished(await submit(solution(1)));
    now += 7 * MINUTE;
    await finished(await submit(solution(2)));
    expect(await result()).toMatchObject({
      end: 'solved', stagesPassed: 2, usedMs: 12 * MINUTE, checking: false,
      stages: [{ passed: true, ms: 5 * MINUTE, submissions: 2 }, { passed: true, ms: 7 * MINUTE, submissions: 1 }],
    });
    expect(await get('/api/interviews/running')).toEqual({ running: null });
  });

  test('it ends exactly when the time is over, also after a restart', async () => {
    await begin();
    now += 10 * MINUTE;
    await server.restart();
    expect(await get('/api/interviews/running')).toEqual({ running: { number: 1, remainingMs: 20 * MINUTE } });
    now += 20 * MINUTE - 1;
    expect(await view()).toMatchObject({ state: 'running', remainingMs: 1 });
    now += 1;
    expect(await result()).toMatchObject({ end: 'time', usedMs: 30 * MINUTE, stagesPassed: 0, stages: [{ ms: 30 * MINUTE, submissions: 0 }, { title: null, ms: null, submissions: 0 }] });
    // This one is a normal submission.
    await finished(await submit(solution(1)));
    expect(await result()).toMatchObject({ stagesPassed: 0, stages: [{ submissions: 0 }, {}] });
  });

  test('a submission that was sent in time counts, even if its tests finish later', async () => {
    await begin();
    now += 30 * MINUTE - 1;
    const id = await submit(solution(1));
    now += 5 * MINUTE;
    expect(await result()).toMatchObject({ checking: true, stagesPassed: 0 });
    await finished(id);
    expect(await result()).toMatchObject({ end: 'time', checking: false, stagesPassed: 1, usedMs: 30 * MINUTE, stages: [{ passed: true, ms: 30 * MINUTE - 1 }, { passed: false, ms: 1 }] });
  });

  test('a submission in time counts even if the app was stopped before its tests', async () => {
    await begin();
    now += MINUTE;
    await request('PUT', `${PROBLEM}/code`, { files: {} });
    server.db.prepare('INSERT INTO interview_submissions (problem_id, stage, sent_at, files) VALUES (?, 1, ?, ?)')
      .run('iv-secret-sum', new Date(now).toISOString(), JSON.stringify(solution(1)));
    now += 60 * MINUTE;
    await server.restart();
    await expect.poll(async () => (await result()).stagesPassed, { timeout: 60_000 }).toBe(1);
    expect((await get<WorkspaceView>(PROBLEM)).stagesPassed).toBe(1);
  });
});

describe('start and end', () => {
  test('each one can be done only once, and only one at a time', async () => {
    expect((await Promise.all([begin(), begin()])).map((r) => r.status).sort()).toEqual([200, 409]);
    // Python is missing in this test, so the time must not begin.
    expect((await begin(2)).json()).toEqual({ message: 'No Python for problems' });
    await request('POST', '/api/interviews/1/give-up');
    expect((await request('POST', '/api/interviews/1/give-up')).status).toBe(409);
    expect((await begin()).json()).toEqual({ message: 'You have already done this interview. Each one can be done only once.' });
    expect((await begin(3)).status).toBe(404);
    expect(await result()).toMatchObject({ end: 'gave_up', usedMs: 0 });
    expect(await get('/api/interviews/last?language=cpp')).toEqual({ interviews: [{ number: 1, date: new Date(now).toISOString(), stagesPassed: 0, stages: 2 }] });
    expect(await get('/api/interviews/last?language=python')).toEqual({ interviews: [] });
  });

  test('the reflection is saved after the end', async () => {
    await begin();
    expect((await request('PUT', '/api/interviews/1/reflection', { text: 'Too early' })).status).toBe(409);
    now += 30 * MINUTE;
    expect((await request('PUT', '/api/interviews/1/reflection', { text: 'Read first.' })).status).toBe(200);
    expect((await result()).reflection).toBe('Read first.');
  });

  test('one of the user\'s own problems with the same id blocks it', async () => {
    await server.addDraft({ id: 'iv-secret-sum', title: 'Mine' });
    expect((await request('POST', '/api/drafts/iv-secret-sum/publish')).status).toBe(409);
    await server.store.publish('iv-secret-sum');
    expect((await begin()).status).toBe(409);
    expect((await get<ProblemList>('/api/problems')).problems.map((p) => p.title)).toEqual(['Mine']);
  });
});
