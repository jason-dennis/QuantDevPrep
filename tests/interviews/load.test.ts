import { mkdir, mkdtemp, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, describe, expect, test } from 'vitest';
import { loadInterviews, parsePlan } from '../../server/interviews/load.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';

const plan = (interviews: unknown, more = {}) => JSON.stringify({ formatVersion: 1, interviews, ...more });
const entry = { problem: 'one', minutes: 60 };

describe('plan.json', () => {
  test('a good plan', () => {
    expect(parsePlan(plan([entry]))).toEqual({ entries: [entry], issues: [] });
  });

  test.each([
    ['{"interviews": "secret-id', 'This is not valid JSON.'],
    ['[]', 'The file must contain one JSON object.'],
    [plan([entry], { note: 1 }), 'Unknown field "note".'],
    [plan([entry], { formatVersion: 2 }), '"formatVersion" must be the number 1.'],
    [plan({}), '"interviews" must be a list.'],
    [plan([1]), 'Interview 1 must be an object with "problem" and "minutes".'],
    [plan([entry, { ...entry, minutes: 30 }]), 'Interview 2 is the same problem as interview 1.'],
    [plan([{ ...entry, title: 'x' }]), 'Interview 1: unknown field "title".'],
    [plan([{ ...entry, problem: '../one' }]), 'Interview 1: "problem" must be the name of a folder.'],
    [plan([{ ...entry, minutes: 1.5 }]), 'Interview 1: "minutes" must be a whole number from 1 to 600.'],
    [plan([{ problem: 'one' }]), 'Interview 1: "minutes" must be a whole number from 1 to 600.'],
  ])('%s', (text, message) => expect(parsePlan(text).issues).toEqual([message]));
});

describe('the folder', () => {
  let root: string;
  beforeEach(async () => { root = await mkdtemp(join(tmpdir(), 'quantdevprep-interviews-')); });
  afterEach(() => rm(root, { recursive: true, force: true }));
  const add = async (id: string, change: Record<string, string> = {}) => {
    for (const [path, text] of Object.entries({ ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), id }), ...change })) {
      await mkdir(dirname(join(root, id, path)), { recursive: true });
      await writeFile(join(root, id, path), text);
    }
  };

  test('good interviews get the category Interview and keep the order of the plan', async () => {
    await add('one');
    await add('two');
    await writeFile(join(root, 'plan.json'), plan([{ problem: 'two', minutes: 45 }, entry]));
    const { interviews, errors } = await loadInterviews(root);
    expect(errors).toEqual([]);
    expect(interviews.map((i) => [i.number, i.minutes, i.problem.manifest.id, i.problem.manifest.category])).toEqual([[1, 45, 'two', 'Interview'], [2, 60, 'one', 'Interview']]);
  });

  test('errors never contain an id, and good interviews still work', async () => {
    await add('secret-good');
    await add('secret-broken', { 'problem.json': '{}' });
    await add('secret-taken');
    await writeFile(join(root, 'plan.json'), plan(['secret-broken', 'secret-good', 'secret-missing', 'secret-taken'].map((problem) => ({ problem, minutes: 10 }))));
    const { interviews, errors, invalid } = await loadInterviews(root, new Set(['secret-taken']));
    expect(errors).toEqual(['Interview 1 is not a valid problem.', 'Interview 3 has no folder.', 'Interview 4 has the same id as a normal problem.']);
    expect(interviews.map((i) => i.number)).toEqual([2]);
    expect(invalid).toMatchObject([{ number: 1, id: 'secret-broken' }]);

    await writeFile(join(root, 'plan.json'), plan([{ problem: 'secret-good', minutes: 10 }]));
    expect((await loadInterviews(root)).errors).toEqual(['2 folders in interviews/ are not in plan.json.']);
    await rm(join(root, 'plan.json'));
    expect((await loadInterviews(root)).errors[0]).toBe('interviews/plan.json: This file is missing.');
  });

  test('no folder means no interviews', async () => {
    expect(await loadInterviews(join(root, 'none'))).toEqual({ interviews: [], errors: [], invalid: [] });
  });
});
