import { afterEach, beforeAll, beforeEach, describe, expect, test } from 'vitest';
import type { FinishedRun, JobKind, ProblemList, RunState, WorkspaceView } from '../../server/api-types.ts';
import { parseProblem } from '../../server/problems/format.ts';
import { detectToolchain, type ToolchainResult } from '../../server/runner/toolchain.ts';
import type { JobResult } from '../../server/runner/types.ts';
import { toView } from '../../server/workspace/view.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { zipFiles } from '../dummy/zip-writer.ts';
import { pythonFiles } from '../dummy/python-problem.ts';
import { testServer } from '../helpers.ts';

import { findPython, python } from '../python.ts';

let toolchain: Promise<ToolchainResult>;
let server: Awaited<ReturnType<typeof testServer>>;
beforeAll(() => { toolchain = detectToolchain(); });
beforeEach(async () => {
  server = await testServer(toolchain);
  await publish();
});
afterEach(() => server.close());

const { problem } = parseProblem(new Map(Object.entries(dummyFiles())));
const solution = (stage: number) => problem!.stages[stage - 1]!.solution;
const URL = '/api/problems/dummy-add';

const publish = async (change = {}) => {
  await server.addDraft(change);
  return request('POST', '/api/drafts/dummy-add/publish');
};
const request = async (method: 'GET' | 'POST' | 'PUT' | 'DELETE', url: string, payload?: object) => {
  const response = await server.app.inject({ method, url, headers: { host: `localhost:${server.port}` }, ...(payload ? { payload } : {}) });
  return { status: response.statusCode, body: response.body, json: <T>() => response.json<T>() };
};
const view = async () => (await request('GET', URL)).json<WorkspaceView>();
const save = (files: Record<string, string>) => request('PUT', `${URL}/code`, { files });
const start = async (kind: JobKind, files: Record<string, string> = {}) =>
  (await request('POST', `${URL}/runs`, { kind, files })).json<{ id: string }>().id;
/** Everything the browser receives about a run. */
const events = async (id: string) => (await request('GET', `/api/runs/${id}/events`)).body;
const lastState = (text: string) => JSON.parse(text.trim().split('\n\n').at(-1)!.slice('data: '.length)) as RunState;
const run = async (kind: JobKind, files: Record<string, string> = {}): Promise<FinishedRun> => {
  const state = lastState(await events(await start(kind, files)));
  if (state.step !== 'done') throw new Error(JSON.stringify(state));
  return state.result;
};

describe('nothing is sent early', () => {
  /** Texts that only exist in parts the user must not have yet. */
  const HIDDEN_TEST = 'CHECK_SUM(-2, -3, -5)';
  const secrets = [HIDDEN_TEST, 'adds_negative_numbers', 'has an operator', 'return a + b', 'Add a list of numbers', 'add_all', 'BENCH('];

  test('in the workspace', async () => {
    const { body } = await request('GET', URL);
    for (const text of secrets) expect(body).not.toContain(text);
    expect(await view()).toMatchObject({
      stage: 1, stagesPassed: 0, totalHints: 2, hints: [], totalTests: 3, visibleTests: ['adds_small_numbers', 'adds_zero'],
      description: expect.stringContaining('adds numbers'), stages: [{ title: 'Add two numbers' }, null], hasBench: false,
    });
  });

  test('through hints, solutions and other addresses', async () => {
    const hint = (stage: number, count: number) => request('POST', `${URL}/hints`, { stage, count });
    expect((await hint(1, 2)).status).toBe(409);
    expect((await hint(2, 1)).status).toBe(403);
    expect((await hint(1, 1)).json()).toEqual({ hints: ['C++ has an operator for this.'] });
    expect((await hint(1, 1)).json<{ hints: string[] }>().hints).toHaveLength(1);
    expect((await hint(1, 2)).json<{ hints: string[] }>().hints).toHaveLength(2);
    expect((await hint(1, 3)).status).toBe(409);
    expect((await view()).hints).toHaveLength(2);

    expect((await request('GET', `${URL}/solution?stage=2`)).status).toBe(403);
    expect((await request('GET', `${URL}/solution?stage=0`)).status).toBe(400);
    expect((await request('GET', `${URL}/solution?stage=1`)).body).toContain('return a + b');
    expect((await request('GET', '/api/drafts/dummy-add')).status).toBe(404);
  });

  test('in the results of failing hidden tests', async () => {
    const id = await start('submit', { ...solution(1), 'src/add.cpp': '#include "add.h"\nNumber add(Number a, Number b) { return a < 0 ? 0 : a + b; }\n' });
    const text = await events(id);
    const state = lastState(text);
    if (state.step !== 'done') throw new Error(text);
    const hidden = state.result.tests.find((t) => t.hidden)!;
    expect(hidden).toMatchObject({
      name: 'adds_negative_numbers', status: 'failed', source: '', output: '',
      failures: [{ line: 0, expression: '', table: { columns: ['a', 'b', 'sum'], expected: [['-2', '-3', '-5']], actual: [['-2', '-3', '0']] } }],
    });
    expect(text).not.toContain('CHECK_SUM');
    expect(text).not.toContain('hidden_tests.cpp');
    const stored = server.db.prepare('SELECT * FROM submissions').get() as { outcome: string; result: string; tests_passed: number };
    expect(stored).toMatchObject({ outcome: 'failed', tests_passed: 2, tests_total: 3 });
    expect(stored.result).not.toContain('CHECK_SUM');
  });

  test('in compiler messages and sanitizer reports', async () => {
    const id = await start('submit', { ...solution(1), 'include/add.h': '#pragma once\n#include "types.h"\n' });
    const text = await events(id);
    expect(lastState(text)).toMatchObject({ step: 'done', result: { compile: { ok: false } } });
    expect(text).not.toContain('CHECK_SUM(-2');
    expect(text).not.toContain('hidden_tests.cpp');

    const hidden = 'tests/hidden_tests.cpp';
    const shown = toView({
      language: 'cpp', passed: false, kind: 'submit', ms: 1, bench: { status: 'not_run', message: '' }, tests: [],
      compile: {
        ok: false, timedOut: false, command: 'c++', output: 'SECRET', ms: 1,
        diagnostics: [{ kind: 'error', file: 'src/a.h', line: 1, column: 1, message: 'bad', detail: `  1 | mine\n${hidden}:4:2: note: here\n  4 | SECRET\n    | ^~\nsrc/a.h:9: note: also\n  9 | more` },
          { kind: 'error', file: hidden, line: 7, column: 3, message: 'no add()', detail: 'SECRET' }],
      },
      sanitizers: {
        asan: { status: 'errors', message: '', reports: [{ title: 'x', file: hidden, line: 4, tests: ['t'], text: `#1 f src/a.h:1\n#2 t ${hidden}:4\n#3 t hidden_tests.cpp:5:6` }] },
        ubsan: { status: 'clean', message: '', reports: [] }, tsan: { status: 'clean', message: '', reports: [] },
      },
    } satisfies JobResult, '');
    expect(shown.compile.diagnostics[0]!.detail).toBe('  1 | mine\nsrc/a.h:9: note: also\n  9 | more');
    expect(shown.compile.diagnostics[1]).toEqual({ kind: 'error', file: '', line: 0, column: 0, message: 'In the hidden tests: no add()', detail: '' });
    expect(JSON.stringify(shown)).not.toMatch(/SECRET|hidden_tests/);
    expect(shown.sanitizers!.asan.reports[0]).toMatchObject({ file: '', line: 0 });
  });
});

describe('code', () => {
  test('is saved, and read-only files are not', async () => {
    expect((await save({ 'src/add.cpp': '// mine' })).status).toBe(200);
    expect((await view()).files.find((f) => f.path === 'src/add.cpp')).toEqual({ path: 'src/add.cpp', content: '// mine', readOnly: false });
    for (const [path, status] of [['include/types.h', 403], ['tests/visible_tests.cpp', 403], ['src/new.cpp', 400], ['../x.cpp', 400], ['__proto__', 400]] as const) {
      const files = JSON.parse(`{"src/add.cpp":"// other","${path}":"x"}`) as Record<string, string>;
      expect([path, (await save(files)).status]).toEqual([path, status]);
      expect([path, (await request('POST', `${URL}/runs`, { kind: 'run', files })).status]).toEqual([path, status]);
    }
    expect((await view()).files.find((f) => f.path === 'src/add.cpp')!.content).toBe('// mine');
  });

  test('survives a new version, together with notes', async () => {
    const notes = { text: 'think', diagram: { classes: [{ id: 1, x: 5, y: 6, name: 'A', fields: '', methods: '' }], lines: [] } };
    expect((await request('PUT', `${URL}/notes`, notes)).status).toBe(200);
    expect((await request('PUT', `${URL}/notes`, { text: 1, diagram: {} })).status).toBe(400);
    const before = (await view()).files;
    await save({ 'src/add.cpp': '// mine' });
    await publish({ title: 'New' });
    // The header was not edited, but it belongs to the code in progress too.
    const files = Object.fromEntries((server.db.prepare('SELECT path, content FROM code').all() as { path: string; content: string }[]).map((r) => [r.path, r.content]));
    expect(files).toEqual({ 'src/add.cpp': '// mine', 'include/add.h': before.find((f) => f.path === 'include/add.h')!.content });
    expect(await view()).toMatchObject({ title: 'New', notes });
  });

  test('only started problems are in progress', async () => {
    const status = async () => (await request('GET', '/api/problems')).json<ProblemList>().problems[0]!.status;
    await view();
    expect(await status()).toBe('Not started');
    await save({ 'src/add.cpp': '//' });
    expect(await status()).toBe('In progress');
  });
});

describe('runs', () => {
  test('Run uses the visible tests and leaves no history', async () => {
    const result = await run('run');
    expect(result).toMatchObject({ passed: false, submission: null, stage: 1, sanitizers: { asan: { status: 'not_run' } } });
    expect(result.tests.map((t) => [t.name, t.status])).toEqual([['adds_small_numbers', 'failed'], ['adds_zero', 'failed']]);
    expect(result.tests[0]).toMatchObject({ source: 'CHECK_EQ(add(2, 3), 5);', failures: [{ line: 4, expected: '5', actual: '0' }] });
    expect(server.db.prepare('SELECT count(*) AS n FROM submissions').get()).toEqual({ n: 0 });
    expect((await view()).run).not.toBeNull();
  });

  test('one run per problem at a time, and no publishing meanwhile', async () => {
    const id = await start('run');
    expect((await request('POST', `${URL}/runs`, { kind: 'run', files: {} })).status).toBe(409);
    expect((await publish()).status).toBe(409);
    await events(id);
    expect((await request('POST', '/api/drafts/dummy-add/publish')).status).toBe(200);
    expect((await view()).run).toBeNull();
    expect((await request('GET', '/api/runs/nope/events')).status).toBe(404);
  });

  test('passing unlocks the next stage, up to solved', async () => {
    // A build that fails is a submission too.
    expect(await run('submit', { 'src/add.cpp': 'broken' })).toMatchObject({ passed: false, submission: 1, compile: { ok: false } });
    expect(await run('submit', solution(1))).toMatchObject({ passed: true, submission: 2, stage: 1, bench: { status: 'disabled' } });
    const second = await view();
    expect(second).toMatchObject({ stage: 2, stagesPassed: 1, hints: [], hasBench: true, best: null, run: null });
    expect(second.stages[1]!.title).toBe('Add a list of numbers');
    expect(second.files.find((f) => f.path === 'src/add.cpp')!.content).toBe(solution(1)['src/add.cpp']);
    expect(second.files.find((f) => f.path.startsWith('tests/'))!.content).toContain('adds_a_list');

    const first = await run('submit', solution(2));
    expect(first).toMatchObject({ passed: true, submission: 3, stage: 2, previousBest: null, bench: { status: 'ok' } });
    expect(await view()).toMatchObject({ stage: 2, stagesPassed: 2, best: { submission: 3 } });
    expect((await request('GET', '/api/problems')).json<ProblemList>().problems[0]).toMatchObject({ status: 'Solved', stagesPassed: 2 });
    expect(await run('submit')).toMatchObject({ passed: true, submission: 4, previousBest: { submission: 3, p50Ns: first.bench!.metrics!.p50Ns } });
    expect(server.db.prepare("SELECT kind, stage FROM activity WHERE kind <> 'draft'").all()).toEqual([{ kind: 'stage_passed', stage: 1 }, { kind: 'solved', stage: 2 }]);

    // Another benchmark cannot be compared, and a new version keeps the history.
    server.db.prepare('UPDATE submissions SET bench_hash = ? WHERE id = 3').run('other benchmark');
    expect((await view()).best).toMatchObject({ submission: 4 });
    await publish({ checks: { ...dummyManifest().checks, tsan: false } });
    expect(await view()).toMatchObject({ stagesPassed: 2 });
    expect(server.db.prepare('SELECT count(*) AS n FROM submissions').get()).toEqual({ n: 4 });
  });
});

test('without a compiler a run says why', async () => {
  const other = await testServer(Promise.resolve({ ok: false, message: 'No C++ compiler was found.' }));
  try {
    await other.addDraft({});
    await other.store.publish('dummy-add');
    const inject = (method: 'GET' | 'POST', url: string, payload?: object) =>
      other.app.inject({ method, url, headers: { host: `localhost:${other.port}` }, ...(payload ? { payload } : {}) });
    const { id } = (await inject('POST', `${URL}/runs`, { kind: 'run', files: {} })).json<{ id: string }>();
    expect(lastState((await inject('GET', `/api/runs/${id}/events`)).body)).toMatchObject({ step: 'error', message: 'No C++ compiler was found.' });
  } finally {
    await other.close();
  }
});

test('work on a bundled problem is kept by its id, also when an import takes its place', async () => {
  await server.close();
  server = await testServer(toolchain, new Map([['dummy-add', problem!]]));
  await save({ 'src/add.cpp': solution(1)['src/add.cpp']! });
  expect(await run('submit', solution(1))).toMatchObject({ passed: true });
  await request('PUT', `${URL}/notes`, { text: 'My note', diagram: { classes: [], lines: [] } });

  const { id } = (await server.app.inject({
    method: 'POST', url: '/api/imports', payload: zipFiles({ ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), title: 'Mine' }) }),
    headers: { host: `localhost:${server.port}`, 'content-type': 'application/zip' },
  })).json<{ id: string }>();
  const importEvents = request('GET', `/api/imports/${id}/events`);
  await expect.poll(async () => (await request('POST', `/api/imports/${id}/decide`, { answer: 'cancel' })).status).toBe(200);
  expect((await importEvents).body).toContain('"published":"Dummy Add","bundled":true');
  expect((await view()).title).toBe('Dummy Add');

  expect((await publish({ title: 'Mine' })).status).toBe(200);
  expect(await view()).toMatchObject({ title: 'Mine', stagesPassed: 1, notes: { text: 'My note' } });
  expect((await request('GET', '/api/problems')).json<ProblemList>().problems).toMatchObject([{ title: 'Mine', stagesPassed: 1, status: 'In progress' }]);
});

describe('Python problems', () => {
  const PY = '/api/problems/dummy-basket';
  const basket = (stage: number) => ({ 'basket.py': pythonFiles()[`stages/0${stage}/solution/basket.py`]! });
  const runOn = async (kind: JobKind, files: Record<string, string>) => {
    const { id } = (await request('POST', `${PY}/runs`, { kind, files })).json<{ id: string }>();
    const text = await events(id);
    return { text, state: lastState(text) };
  };
  const missing = () => Promise.resolve({ ok: false as const, message: 'Run npm run setup-python' });
  const restart = async (compiler: Promise<ToolchainResult>, find: typeof findPython | typeof missing) => {
    await server.close();
    server = await testServer(compiler, undefined, find);
    await publish();
    await server.addPythonDraft();
    await server.store.publish('dummy-basket');
  };

  test.skipIf(!python)('run without a C++ compiler, and only C++ problems miss it', async () => {
    await restart(Promise.resolve({ ok: false, message: 'No C++ compiler' }), findPython);
    expect((await request('GET', PY)).json<WorkspaceView>()).toMatchObject({
      language: 'python', hasBench: false, totalTests: 3, visibleTests: ['test_counts_fruit', 'test_empty'],
      files: [{ path: 'basket.py', readOnly: false }, { path: 'fruit.py', readOnly: true }, { path: 'tests/visible_tests.py', readOnly: true }],
    });
    expect((await request('PUT', `${PY}/code`, { files: { 'tests/visible_tests.py': '' } })).status).toBe(403);

    const failed = await runOn('submit', {});
    expect(failed.state).toMatchObject({ result: { passed: false, tests: [
      { name: 'test_counts_fruit', source: 'print("counting")\ncheck_eq(count(NAMES), 2)', output: 'counting', failures: [{ line: 8, expected: '2', actual: '0' }] },
      { name: 'test_empty', status: 'passed' },
      { name: 'test_secret_stones', source: '', output: '', failures: [{ line: 0, expression: '', expected: '1', actual: '0' }] },
    ] } });
    expect(failed.text).not.toContain('["stone", "pear"]');
    expect(failed.text).not.toMatch(/sanitizers|bench|asan|hidden_tests/);
    expect((await runOn('submit', { 'basket.py': 'def count(' })).state).toMatchObject({ result: { compile: { ok: false } } });
    expect((await runOn('submit', basket(1))).state).toMatchObject({ result: { passed: true, submission: 3 } });
    expect((await runOn('submit', basket(2))).state).toMatchObject({ result: { passed: true } });

    const rows = (await request('GET', '/api/submissions')).json<{ language: string; result: string; total: number; sanitizers: null }[]>();
    expect(rows.map((r) => [r.language, r.result, r.total, r.sanitizers])).toEqual([
      ['python', 'Passed', 1, null], ['python', 'Passed', 3, null], ['python', 'Syntax error', 3, null], ['python', 'Tests failed', 3, null],
    ]);
    expect(lastState(await events(await start('run')))).toMatchObject({ step: 'error', message: 'No C++ compiler' });
  });

  test('without Python they say what to do, and C++ works as before', async () => {
    await restart(toolchain, missing);
    expect((await request('GET', '/api/python')).json()).toEqual({ state: 'missing', message: 'Run npm run setup-python' });
    expect((await runOn('run', {})).state).toMatchObject({ step: 'error', message: 'Run npm run setup-python' });
    expect(await run('run', solution(1))).toMatchObject({ passed: true });
  });
});
