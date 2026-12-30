import { afterEach, beforeEach, expect, test } from 'vitest';
import type { AskedQuestion, MathsReply, ProbabilityList, ProbabilityView, QuizList, QuizReply, QuizStart, StructureList, StructureTry, StructureView } from '../../server/api-types.ts';
import { solveMaths } from '../dummy/solve-maths.ts';
import { dummyDrills } from '../dummy/drills.ts';
import { testServer } from '../helpers.ts';

const DAY = 24 * 60 * 60_000;
let server: Awaited<ReturnType<typeof testServer>>;
let now: number;
beforeEach(async () => {
  now = new Date(2026, 4, 10, 12).getTime();
  const drills = { ...dummyDrills(), broken: [{ file: 'quiz/bad.json', part: 'quiz' as const, issues: [] }] };
  server = await testServer(Promise.resolve({ ok: false, message: 'none' }), undefined, undefined, undefined, { drills, clock: () => now });
});
afterEach(() => server.close());

const call = async (method: 'GET' | 'POST', path: string, payload?: object) => {
  const response = await server.app.inject({ method, url: `/api/drills/${path}`, headers: { host: `localhost:${server.port}` }, ...(payload ? { payload } : {}) });
  return { status: response.statusCode, body: response.body, json: <T>() => response.json<T>() };
};
const get = async <T>(path: string) => (await call('GET', path)).json<T>();
const post = async <T>(path: string, payload?: object) => (await call('POST', path, payload)).json<T>();
const counts = async () => { const { total, due, new: fresh, known } = (await get<QuizList>('quiz')).all; return { total, due, new: fresh, known }; };

/** Answers one question, right or wrong. */
const reply = async (id: string, q: AskedQuestion, right: boolean): Promise<Extract<QuizReply, { state: 'answered' }>> => {
  const { position } = q;
  if (q.type === 'open') {
    expect(await post(`quiz/sessions/${id}/answer`, { position, answer: 'Because' })).toEqual({ state: 'points', points: ['Finds bugs', 'Allows changes', 'Shows how it is used'] });
    return post(`quiz/sessions/${id}/ticks`, { position, ticks: [true, right, false] });
  }
  const answer = q.type === 'number' ? (right ? '25%' : '24') : right ? '[1,2]' : '[2]';
  return post(`quiz/sessions/${id}/answer`, q.type === 'choice' ? { position, option: q.options.findIndex((o) => (o === 'Apple') === right) } : { position, answer });
};
const session = async (right: (q: AskedQuestion) => boolean) => {
  const { id, next } = await post<QuizStart>('quiz/sessions', {});
  const asked: AskedQuestion[] = [];
  for (let q: AskedQuestion | null = next; q;) {
    asked.push(q);
    const answered = await reply(id, q, right(q));
    expect(answered.feedback.right).toBe(right(q));
    q = answered.next;
    if (!q) return { asked, summary: answered.summary! };
  }
  throw new Error('unreachable');
};

test('a quiz session sends no answer early', async () => {
  const start = await call('POST', 'quiz/sessions', { section: 'dummy' });
  const { id, next } = start.json<QuizStart>();
  expect(next).toEqual({ position: 1, total: 4, section: 'Dummy Section', type: 'choice', question: 'Which one is a fruit?', options: expect.arrayContaining(['Apple', 'Stone', 'Chair', 'Cloud']), again: false });
  for (const secret of ['grows', '"answer"', 'explanation']) expect(start.body).not.toContain(secret);

  const first = await reply(id, next, true);
  expect(first.feedback).toEqual({ right: true, answer: 'Apple', points: [], explanation: 'It grows on a tree.' });
  // The next question comes with it, but without its answer.
  expect(JSON.stringify(first.next)).not.toMatch(/25|quarter/);
  expect((await call('POST', `quiz/sessions/${id}/answer`, { position: 1, option: 0 })).status).toBe(409);
  // No number is no answer, so nothing is lost.
  for (const answer of ['', 'abc', '1/0']) expect((await call('POST', `quiz/sessions/${id}/answer`, { position: 2, answer })).status).toBe(400);
  expect((await reply(id, first.next!, true)).feedback.answer).toBe('25');
  expect((await call('POST', `quiz/sessions/${id}/ticks`, { position: 3, ticks: [true, true, true] })).status).toBe(409);
  expect((await call('POST', 'quiz/sessions', { section: 'none' })).status).toBe(404);
  expect((await call('POST', 'quiz/sessions/none/answer', { position: 1, option: 1 })).status).toBe(404);
  expect((await get<QuizList>('quiz')).errors).toEqual([expect.stringContaining('quiz/bad.json')]);
});

test('a wrong question comes again at the end, and the second answer does not change its box', async () => {
  expect(await counts()).toEqual({ total: 4, due: 0, new: 4, known: 0 });
  const { asked, summary } = await session((q) => q.type !== 'number' || q.again);
  expect(asked.map((q) => [q.position, q.total, q.again]).at(-1)).toEqual([5, 5, true]);
  expect(asked.at(-1)!.type).toBe('number');
  expect(summary).toEqual({ questions: 4, right: 3, wrong: [{ question: 'How much is 1/4 in percent?', answer: '25', points: [], explanation: 'A quarter of 100.' }] });
  // Box 0 is due on the same day, and box 1 on the next one.
  expect(await counts()).toEqual({ total: 4, due: 1, new: 0, known: 0 });
  now = new Date(2026, 4, 11, 3, 59).getTime();
  expect((await counts()).due).toBe(1);
  now += 60_000;
  expect((await counts()).due).toBe(4);
});

test('known questions are in box 4 or 5, and nothing is due then', async () => {
  for (const days of [0, 1, 3, 7]) {
    now += days * DAY;
    await session(() => true);
  }
  expect(await counts()).toEqual({ total: 4, due: 0, new: 0, known: 4 });
  expect(await call('POST', 'quiz/sessions', {})).toMatchObject({ status: 409 });
});

test('a scenario shows each step only after the one before', async () => {
  const before = await call('GET', 'structures/s-dummy');
  expect(before.body + (await call('GET', 'structures')).body).not.toMatch(/secret|Late point/i);
  expect((await call('POST', 'structures/s-dummy/tries', { answer: ' ' })).status).toBe(400);

  const first = await call('POST', 'structures/s-dummy/tries', { answer: 'A map' });
  const { id } = first.json<StructureTry>();
  expect(first.json()).toMatchObject({ first: { answer: 'A map', solution: 'A secret hash table.', trap: 'A secret trap.', ticks: null }, change: null, result: null });
  expect(first.body).not.toContain('change comes');
  expect((await call('POST', 'structures/s-dummy/tries', { answer: 'Again' })).status).toBe(409);
  expect((await call('POST', `structure-tries/${id}`, { answer: 'Too early' })).status).toBe(409);
  expect((await call('POST', `structure-tries/${id}`, { ticks: [true] })).status).toBe(400);

  const second = await call('POST', `structure-tries/${id}`, { ticks: [true, true, false] });
  expect(second.json()).toMatchObject({ change: { story: 'Now a secret change comes.', answered: null } });
  expect(second.body).not.toMatch(/secret tree|Late point/);
  // Closing the page loses nothing.
  expect((await get<StructureView>('structures/s-dummy')).current).toEqual(second.json());
  expect(await post(`structure-tries/${id}`, { answer: 'A tree' })).toMatchObject({ change: { answered: { solution: 'A secret tree.', points: ['Late point one', 'Late point two'] } } });
  expect(await post(`structure-tries/${id}`, { ticks: [true, false] })).toMatchObject({ result: { ticks: 3, points: 5 } });
  expect((await call('POST', `structure-tries/${id}`, { ticks: [true, true] })).status).toBe(409);

  // A second try keeps the first one, and the best result.
  const again = (await post<StructureTry>('structures/s-dummy/tries', { answer: 'Nothing' })).id;
  await post(`structure-tries/${again}`, { ticks: [false, false, false] });
  await post(`structure-tries/${again}`, { answer: 'x' });
  await post(`structure-tries/${again}`, { ticks: [false, false] });
  expect((await get<StructureView>('structures/s-dummy')).earlier.map((t) => t.first.answer)).toEqual(['Nothing', 'A map']);
  expect((await get<StructureList>('structures')).scenarios).toEqual([{ id: 's-dummy', title: 'Dummy Phone Book', difficulty: 'Easy', tries: 2, best: { ticks: 3, points: 5 } }]);
});

test('probability: the explanation comes after a right answer or "Show the answer"', async () => {
  const coin = 'probability/p-dummy-coin', die = 'probability/p-dummy-die';
  const states = async () => (await get<ProbabilityList>('probability')).problems.map((p) => p.state);
  const early = [await call('GET', 'probability'), await call('GET', coin), await call('POST', `${coin}/answer`, { answer: '1/2' }), await call('POST', `${coin}/answer`, { answer: '1/0' })];
  expect(early.map((r) => r.status)).toEqual([200, 200, 200, 400]);
  for (const { body } of early) expect(body).not.toMatch(/secret|"3\/8"/);
  expect(await states()).toEqual(['new', 'new']);

  expect(await post(`${coin}/hint`)).toEqual({ hint: 'Count the secret cases.' });
  expect((await get<ProbabilityView>(coin)).hint).toBe('Count the secret cases.');
  expect(await post(`${coin}/answer`, { answer: '37,5 %' })).toEqual({ right: true, solution: { answer: '3/8', explanation: 'There are 8 secret cases.', topic: 'Dummy Topic' } });
  expect(await post(`${die}/show`)).toMatchObject({ answer: '6' });
  await post(`${die}/answer`, { answer: '6' });
  await post(`${coin}/show`);
  expect(await states()).toEqual(['solved_with_hint', 'shown']);
});

test('the mode "Mixed" hides the topic and ends when nothing is new', async () => {
  const one = await call('GET', 'probability-mixed');
  expect(one.json<{ problem: ProbabilityView }>().problem.topic).toBeNull();
  expect(one.body).not.toMatch(/Topic/);
  const { problem } = one.json<{ problem: ProbabilityView }>();
  for (let i = 0; i < 5; i++) expect((await get<{ problem: ProbabilityView }>(`probability-mixed?except=${problem.id}`)).problem.id).not.toBe(problem.id);
  for (const { id } of (await get<ProbabilityList>('probability')).problems) await post(`probability/${id}/show`);
  expect(await get('probability-mixed')).toEqual({ problem: null });
});

test('mental maths counts points, and saves only complete runs', async () => {
  type Running = Extract<MathsReply, { state: 'running' }>;
  let run = await post<Running>('maths', { level: 1, minutes: 2 });
  const { id } = run;
  const answer = async (text: string) => { run = await post<Running>(`maths/${id}/answer`, { number: run.number, answer: text }); return run; };
  expect(JSON.stringify(run)).not.toContain('answer');
  expect((await call('POST', `maths/${id}/answer`, { number: 1, answer: 'x' })).status).toBe(400);
  await answer(solveMaths(run.question));
  await answer(solveMaths(run.question));
  await answer('');
  const { question } = run;
  const right = solveMaths(question);
  await answer('99999');
  expect((await call('POST', `maths/${id}/answer`, { number: 1, answer: '1' })).status).toBe(409);
  expect(run).toMatchObject({ state: 'running', number: 5, remainingMs: 120_000 });
  expect(await get('maths/history?level=1&minutes=2')).toEqual({ runs: [] });
  now += 120_000 - 1;
  expect(await get(`maths/${id}`)).toMatchObject({ state: 'running', remainingMs: 1 });
  now += 1;
  // This answer is too late.
  expect(await post(`maths/${id}/answer`, { number: 5, answer: solveMaths(run.question) })).toEqual({
    state: 'done', result: { points: 1, right: 2, wrong: 1, skipped: 1, secondsPerQuestion: 30, mistakes: [{ question, typed: '99999', answer: right }] },
  });
  expect((await call('GET', `maths/${id}`)).status).toBe(404);
  expect(await get('maths/history?level=1&minutes=2')).toMatchObject({ runs: [{ points: 1 }] });
  expect(await get('maths/history?level=1&minutes=5')).toEqual({ runs: [] });
  for (const wrong of [{ level: 4, minutes: 2 }, { level: 1, minutes: 3 }]) expect((await call('POST', 'maths', wrong)).status).toBe(400);
});
