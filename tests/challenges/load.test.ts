import { execFile } from 'node:child_process';
import { mkdir, mkdtemp, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterAll, describe, expect, test } from 'vitest';
import { parseChallenge, toPoints } from '../../server/challenges/format.ts';
import { loadChallenges } from '../../server/challenges/load.ts';
import { challengeFiles, challengeSettings, cppStrategy } from '../dummy/challenge.ts';
import { hasPackages } from '../python.ts';

const folders: string[] = [];
afterAll(async () => { for (const f of folders) await rm(f, { recursive: true, force: true }); });
async function root(all: Record<string, Record<string, string>>): Promise<string> {
  const folder = await mkdtemp(join(tmpdir(), 'quantdevprep-challenges-'));
  folders.push(folder);
  for (const [name, files] of Object.entries(all))
    for (const [path, text] of Object.entries(files)) {
      await mkdir(dirname(join(folder, name, path)), { recursive: true });
      await writeFile(join(folder, name, path), text);
    }
  return folder;
}

type Settings = ReturnType<typeof challengeSettings>;
/** The issues after a change to challenge.json, as one text. */
const settingsIssues = (change: (s: Settings & Record<string, unknown>) => void, language: 'cpp' | 'python' = 'cpp'): string => {
  const settings = structuredClone(challengeSettings(language)) as Settings & Record<string, unknown>;
  change(settings);
  const files = { ...challengeFiles(language), 'challenge.json': JSON.stringify(settings) };
  return parseChallenge(new Map(Object.entries(files))).issues.map((i) => `${i.path}: ${i.message}`).join('\n');
};
const fileIssues = (change: (files: Record<string, string>) => void, language: 'cpp' | 'python' = 'cpp') => {
  const files = challengeFiles(language);
  change(files);
  return parseChallenge(new Map(Object.entries(files))).issues;
};

describe('format', () => {
  test('both languages are read', () => {
    for (const language of ['cpp', 'python'] as const) {
      const { challenge, issues } = parseChallenge(new Map(Object.entries(challengeFiles(language))));
      expect(issues).toEqual([]);
      expect(challenge).toMatchObject({ language, hints: ['A larger number is better.', 'Try 30.'], timeLimitSeconds: 3, sets: { practice: { seeds: [1, 2, 3] } } });
      expect(challenge!.starter).toContain('TODO');
      expect(challenge!.baseline).toContain('simple secret');
      expect(challenge!.reference).toContain('reference secret');
      expect(Object.keys(challenge!.market)).toEqual(language === 'cpp' ? ['market.h', 'run_day.cpp'] : ['market.py']);
    }
  });

  test.each<[string, (s: Settings & Record<string, unknown>) => void]>([
    ['Unknown field "category"', (s) => { s.category = 'x'; }],
    ['Unknown field "sets.extra"', (s) => { Object.assign(s.sets, { extra: {} }); }],
    ['Unknown field "sets.score.days"', (s) => { Object.assign(s.sets.score, { days: 4 }); }],
    ['"formatVersion" must be', (s) => { s.formatVersion = 2; }],
    ['"id" must be', (s) => { s.id = 'Dummy Game'; }],
    ['"title" must be', (s) => { s.title = ''; }],
    ['"summary" must be', (s) => { s.summary = 'two\nlines'; }],
    ['"language" must be', (s) => { delete (s as Partial<Settings>).language; }],
    ['"difficulty" must be', (s) => { s.difficulty = 'Trivial'; }],
    ['"timeLimitSeconds" must be', (s) => { s.timeLimitSeconds = 0; }],
    ['"sets" must be', (s) => { delete (s as Partial<Settings>).sets; }],
    ['"sets.final" must be', (s) => { delete (s.sets as Partial<Settings['sets']>).final; }],
    ['"sets.score.seeds" must be', (s) => { s.sets.score.seeds = []; }],
    ['"sets.score.seeds" must be', (s) => { s.sets.score.seeds = [1.5]; }],
    ['The seed 2 is twice in "sets.practice"', (s) => { s.sets.practice.seeds = [1, 2, 2]; }],
    ['The seed 3 is in "sets.practice" and in "sets.final"', (s) => { s.sets.final.seeds = [3]; }],
    ['"sets.score.baseline" must be a number', (s) => { Object.assign(s.sets.score, { baseline: '10' }); }],
    ['"sets.score.reference" must be larger than "sets.score.baseline"', (s) => { s.sets.score.reference = 10; }],
  ])('%s', (message, change) => {
    expect(settingsIssues(change)).toContain(`challenge.json: ${message}`);
  });

  test('the id of a Python challenge begins with py-', () => {
    expect(settingsIssues((s) => { s.id = 'dummy-game'; }, 'python')).toContain('must begin with "py-"');
  });

  test('missing, empty and unexpected files', () => {
    const missing = 'This file is missing.';
    for (const path of Object.keys(challengeFiles()).filter((p) => p !== 'hints/2.md'))
      expect(fileIssues((f) => { delete f[path]; })).toContainEqual({ path, message: missing });
    expect(fileIssues((f) => { delete f['market/market.py']; }, 'python')).toEqual([{ path: 'market/market.py', message: missing }]);
    expect(fileIssues((f) => { f['hints/4.md'] = 'x'; })).toEqual([{ path: 'hints/3.md', message: missing }]);
    expect(fileIssues((f) => { f['description.md'] = ' \n'; })).toEqual([{ path: 'description.md', message: 'This file is empty.' }]);
    for (const path of ['starter/extra.h', 'solution/strategy.py', 'market/data.csv', 'notes.md'])
      expect(fileIssues((f) => { f[path] = 'x'; })).toEqual([{ path, message: expect.stringContaining('Unexpected file') }]);
    expect(fileIssues((f) => { f['challenge.json'] = '{'; })[0]!.message).toContain('not valid JSON');
  });
});

test('points begin at 0 and have no upper limit', () => {
  const set = { seeds: [1], baseline: -60, reference: -50 };
  expect([-70, -60, -55, -50, -30].map((result) => toPoints(result, set))).toEqual([0, 0, 50, 100, 300]);
});

test('a broken folder does not stop the others', async () => {
  const folder = await root({ 'dummy-game': challengeFiles(), 'other-name': challengeFiles(), broken: { 'challenge.json': '{}' }, '.hidden': { x: '' } });
  await writeFile(join(folder, 'README.md'), 'Not a challenge.');
  const { challenges, skipped } = await loadChallenges(folder);
  expect([...challenges.keys()]).toEqual(['dummy-game']);
  expect(skipped.map((s) => s.folder)).toEqual(['broken', 'other-name']);
  expect(skipped[1]!.issues[0]!.message).toContain('the folder is named "other-name"');
  expect(await loadChallenges(join(folder, 'missing'))).toEqual({ challenges: new Map(), skipped: [] });
});

describe('check-challenges', () => {
  const check = (folder: string, args: string[] = [], env: NodeJS.ProcessEnv = {}) => new Promise<{ code: number; output: string }>((resolve) => {
    execFile(process.execPath, ['--import', 'tsx', 'server/challenges/check-cli.ts', ...args], { env: { ...process.env, QDP_CHALLENGES_DIR: folder, ...env } },
      (error, stdout, stderr) => resolve({ code: error ? Number(error.code) : 0, output: stdout + stderr }));
  });
  const variant = (id: string, change: (files: Record<string, string>, settings: Settings) => void) => {
    const files = challengeFiles();
    const settings = { ...structuredClone(challengeSettings()), id };
    change(files, settings);
    files['challenge.json'] = JSON.stringify(settings);
    return files;
  };

  test('finds wrong values, errors and slow strategies', async () => {
    const folder = await root({
      'dummy-game': challengeFiles(),
      'almost-right': variant('almost-right', (_, s) => { s.sets.score.reference = 20.05; }),
      'wrong-value': variant('wrong-value', (_, s) => { s.sets.final.reference = 20.2; }),
      'bad-starter': variant('bad-starter', (f) => { f['starter/strategy.h'] = cppStrategy('return 5000;'); }),
      'too-slow': variant('too-slow', (f, s) => { s.timeLimitSeconds = 1; f['solution/strategy.h'] = cppStrategy('for (volatile int i = 0; ; i = i + 1) {}'); }),
      'no-build': variant('no-build', (f) => { f['baseline/strategy.h'] = cppStrategy('return x;'); }),
      'no-format': { 'challenge.json': '{}' },
    });
    const [all, one, unknown] = await Promise.all([check(folder), check(folder, ['dummy-game']), check(folder, ['nothing'])]);
    expect(one).toMatchObject({ code: 0, output: expect.stringMatching(/passed {2}dummy-game[\s\S]*reference, final: 20\.0000, .* s of 3 s[\s\S]*1 checked, 1 passed, 0 failed/) });
    expect(unknown).toMatchObject({ code: 2, output: expect.stringContaining('Not found') });
    expect(all.code).toBe(1);
    expect(all.output).toMatch(/passed {2}almost-right/);
    expect(all.output).toContain('reference, final: the result is 20, but 20.2 is stored');
    expect(all.output).toContain('starter, practice: On day 1 of 3: play: the value is too large');
    expect(all.output).toContain('reference, score: Stopped after 1 s, on day 1 of 4');
    expect(all.output).toContain('baseline: it does not build: strategy.h:');
    expect(all.output).toContain('7 checked, 2 passed, 5 failed: bad-starter, no-build, no-format, too-slow, wrong-value');
  });

  test('checks each language with its own tools', async () => {
    const folder = await root({ 'dummy-game': challengeFiles(), 'py-dummy-game': challengeFiles('python') });
    const [noPython, both] = await Promise.all([check(folder, [], { QDP_PYTHON: '/nothing' }), hasPackages ? check(folder) : null]);
    expect(noPython).toMatchObject({ code: 2, output: expect.stringMatching(/passed {2}dummy-game[\s\S]*NOT CHECKED {2}py-dummy-game/) });
    if (both) expect(both).toMatchObject({ code: 0, output: expect.stringContaining('2 checked, 2 passed') });
  });
});
