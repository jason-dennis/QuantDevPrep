import { afterEach, beforeAll, beforeEach, describe, expect, test } from 'vitest';
import type { ChallengeList, ChallengeRunState, ChallengeView, PracticeResult, ScoredResult, SetName } from '../../server/api-types.ts';
import { detectToolchain, type ToolchainResult } from '../../server/runner/toolchain.ts';
import { cppStrategy, dummyChallenge, pythonStrategy } from '../dummy/challenge.ts';
import { testServer } from '../helpers.ts';
import { findPython, python } from '../python.ts';

let toolchain: Promise<ToolchainResult>;
let server: Awaited<ReturnType<typeof testServer>>;
const loaded = () => ({
  challenges: new Map([dummyChallenge(), dummyChallenge('python')].map((c) => [c.id, c])),
  skipped: [{ folder: 'broken', issues: [{ path: 'challenge.json', message: 'This file is missing.' }] }],
});
beforeAll(() => { toolchain = detectToolchain(); });
beforeEach(async () => { server = await testServer(toolchain, undefined, findPython, loaded()); });
afterEach(() => server.close());

const URL = '/api/challenges/dummy-game';
const request = async (method: 'GET' | 'POST' | 'PUT', url: string, payload?: object) => {
  const response = await server.app.inject({ method, url, headers: { host: `localhost:${server.port}` }, ...(payload ? { payload } : {}) });
  return { status: response.statusCode, body: response.body, json: <T>() => response.json<T>() };
};
const view = async (url = URL) => (await request('GET', url)).json<ChallengeView>();
const start = (kind: SetName, code?: string, url = URL) => request('POST', `${url}/runs`, { kind, ...(code === undefined ? {} : { code }) });
/** Everything the browser receives about a run. */
const events = async (id: string) => (await request('GET', `/api/challenge-runs/${id}/events`)).body;
const lastState = (text: string) => JSON.parse(text.trim().split('\n\n').at(-1)!.slice('data: '.length)) as ChallengeRunState;
const run = async <T = ScoredResult>(kind: SetName, code?: string, url = URL): Promise<T> => {
  const state = lastState(await events((await start(kind, code, url)).json<{ id: string }>().id));
  if (state.step !== 'done') throw new Error(JSON.stringify(state));
  return state.result as T;
};
const rows = () => server.db.prepare('SELECT kind, points, error, code FROM challenge_runs ORDER BY id').all();

test('the list has both languages, the best points and broken folders', async () => {
  const list = async () => (await request('GET', '/api/challenges')).json<ChallengeList>();
  expect(await list()).toEqual({
    challenges: [
      { id: 'dummy-game', language: 'cpp', title: 'Dummy Game', summary: 'Return a large number.', difficulty: 'Easy', bestScore: null, finalScore: null },
      { id: 'py-dummy-game', language: 'python', title: 'Python Dummy Game', summary: 'Return a large number.', difficulty: 'Easy', bestScore: null, finalScore: null },
    ],
    errors: ['The folder challenges/broken is not a valid challenge (challenge.json: This file is missing.)'],
  });
  await run('score', cppStrategy('return 25;'));
  await run('score', cppStrategy('return 15;'));
  await run('score', 'broken');
  await run('final', cppStrategy('return 18;'));
  expect((await list()).challenges[0]).toMatchObject({ bestScore: 150, finalScore: 80 });
  expect((await list()).challenges[1]).toMatchObject({ bestScore: null, finalScore: null });
});

test('code and hints are saved, and the starter stays available', async () => {
  const first = await view();
  expect(first.files.map((f) => [f.path, f.readOnly])).toEqual([['strategy.h', false], ['market.h', true], ['run_day.cpp', true]]);
  expect(first.files[0]!.content).toBe(first.starter);
  expect(first).toMatchObject({ hints: [], totalHints: 2, history: [], practicePoints: null, run: null, timeLimitSeconds: 3 });
  expect((await request('PUT', `${URL}/code`, { code: '// mine' })).status).toBe(200);
  expect(await view()).toMatchObject({ starter: first.starter, files: [{ content: '// mine' }, {}, {}] });

  const hint = (count: number) => request('POST', `${URL}/hints`, { count });
  expect((await hint(2)).status).toBe(409);
  expect((await hint(1)).json()).toEqual({ hints: ['A larger number is better.'] });
  expect((await hint(2)).json<{ hints: string[] }>().hints).toHaveLength(2);
  expect((await hint(3)).status).toBe(409);
  expect((await view()).hints).toHaveLength(2);
  for (const url of ['/api/challenges/nothing', '/api/challenges/nothing/reference', `${URL}/history/1`, '/api/challenge-runs/x/events']) expect((await request('GET', url)).status).toBe(404);
});

test('practice shows everything and leaves no history', async () => {
  const result = await run<PracticeResult>('practice', cppStrategy('return 25;'));
  expect(result).toMatchObject({ points: 150, result: 25, error: '', compile: { ok: true }, sanitizers: { asan: { status: 'clean' } } });
  expect(result.days).toHaveLength(3);
  expect(rows()).toEqual([]);
  expect(await view()).toMatchObject({ practicePoints: 150, history: [], run: expect.any(String) });
  // The last points stay after a run without any.
  expect(await run('practice', cppStrategy('return 5000;'))).toMatchObject({ points: null, error: 'On day 1 of 3: play: the value is too large' });
  expect((await view()).practicePoints).toBe(150);
});

describe('no secret data is sent', () => {
  test('of score and final runs', async () => {
    let all = '';
    server.app.addHook('onSend', async (_request, _reply, payload) => { if (typeof payload === 'string') all += payload; });
    const log = '#include <cstdio>\n' + cppStrategy('std::printf("printed %d\\n", day); int unused_name; return 12.25 + day;');
    const texts: string[] = [];
    for (const kind of ['score', 'final'] as const) texts.push(await events((await start(kind, log)).json<{ id: string }>().id));
    for (const text of texts) {
      const state = lastState(text);
      expect(state).toMatchObject({ step: 'done', result: { points: 47.5, result: 14.75, error: '', diagnostics: [] } });
      if (state.step === 'done') expect(Object.keys(state.result).sort()).toEqual(['diagnostics', 'error', 'ms', 'points', 'result']);
    }
    // An error names the day, but not the seed.
    texts.push(await events((await start('score', cppStrategy('return day == 3 ? 5000 : 20;'))).json<{ id: string }>().id));
    expect(lastState(texts[2]!)).toMatchObject({ result: { points: null, result: null, error: 'On day 3 of 4: play: the value is too large' } });
    await request('GET', '/api/challenges');
    await request('GET', `${URL}/history/1`);
    await view();
    for (const secret of [/77000|88000/, /seed"/, /Secret detail"/, /printed 1/, /13\.25/, /simple secret/, /reference secret/, /"baseline"/])
      expect(all + texts.join('')).not.toMatch(secret);
    expect((await request('GET', `${URL}/reference`)).body).toContain('reference secret');
  });

  test('of compiler errors', async () => {
    expect(await run('score', cppStrategy('int unused; return x;'))).toMatchObject({
      points: null, ms: null, error: 'The build failed', diagnostics: [{ kind: 'error', file: 'strategy.h', line: 8 }],
    });
  });
});

describe('the final run', () => {
  const good = cppStrategy('return 20;');

  test('is possible again after an error, but only once with a result', async () => {
    await run('final', 'broken');
    await run('final', cppStrategy('return 5000;'));
    await run('final', cppStrategy('__builtin_trap(); return 0;'));
    expect((await view()).history).toHaveLength(3);
    expect(await run('final', good)).toMatchObject({ points: 100 });
    const again = await start('final', '// other');
    expect(again).toMatchObject({ status: 409, body: expect.stringContaining('already used') });
    // The refused request did not change the code either.
    expect((await view()).files[0]!.content).toBe(good);
    expect(await run('score', good)).toMatchObject({ points: 100 });
    expect(rows()).toHaveLength(5);
  });

  test('is possible once with two requests at the same time', async () => {
    const answers = await Promise.all([start('final', good), start('final', good), start('final', good)]);
    expect(answers.map((a) => a.status).sort()).toEqual([200, 409, 409]);
    await events(answers.find((a) => a.status === 200)!.json<{ id: string }>().id);
    expect((await start('final', good)).status).toBe(409);
    expect(rows()).toEqual([{ kind: 'final', points: 100, error: '', code: good }]);
  });

  test('shows nothing if another process was faster', async () => {
    const { id } = (await start('final', good)).json<{ id: string }>();
    server.db.prepare("INSERT INTO challenge_runs (challenge_id, kind, created_at, points, error, code) VALUES ('dummy-game', 'final', '', 50, '', '')").run();
    const text = await events(id);
    expect(lastState(text)).toEqual({ step: 'error', kind: 'final', message: 'The final run of this challenge was already used.' });
    expect(text).not.toContain('points');
  });
});

test('the history has the code of every run', async () => {
  const codes = [cppStrategy('return 12;'), cppStrategy('return 14;')];
  for (const code of codes) await run('score', code);
  const { history } = await view();
  expect(history.map((h) => [h.kind, h.points])).toEqual([['score', 40], ['score', 20]]);
  expect((await request('GET', `${URL}/history/${history[1]!.id}`)).json()).toEqual({ code: codes[0] });
  // The number belongs to another challenge.
  expect((await request('GET', `/api/challenges/py-dummy-game/history/${history[1]!.id}`)).status).toBe(404);
});

test('one run per challenge at a time', async () => {
  const { id } = (await start('practice')).json<{ id: string }>();
  expect((await start('score')).status).toBe(409);
  await events(id);
  expect((await start('score')).status).toBe(200);
});

test.skipIf(!python)('Python has no sanitizers', async () => {
  const url = '/api/challenges/py-dummy-game';
  const result = await run<PracticeResult>('practice', pythonStrategy('return 20'), url);
  expect(result).toMatchObject({ points: 100, compile: { ok: true, diagnostics: [] } });
  expect(result.sanitizers).toBeUndefined();
  expect(await run('final', pythonStrategy('return = 1'), url)).toMatchObject({ points: null, error: 'The strategy has a syntax error', diagnostics: [{ file: 'strategy.py', line: 3 }] });
  expect(await run('final', pythonStrategy('return 20'), url)).toMatchObject({ points: 100 });
});

test('without a compiler, a run says why and does not count', async () => {
  await server.close();
  server = await testServer(Promise.resolve({ ok: false, message: 'No C++ compiler was found.' }), undefined, undefined, loaded());
  const { id } = (await start('final')).json<{ id: string }>();
  expect(lastState(await events(id))).toMatchObject({ step: 'error', message: 'No C++ compiler was found.' });
  expect(rows()).toEqual([]);
});
