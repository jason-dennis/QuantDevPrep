import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, beforeEach, describe, expect, test } from 'vitest';
import { parseProbability, parseQuiz, parseStructures } from '../../server/drills/format.ts';
import { loadDrills } from '../../server/drills/load.ts';
import { probabilityFile, quizFile, structuresFile, writeDrills } from '../dummy/drills.ts';

const quiz = (index: number, change: object) => JSON.stringify({ ...quizFile, questions: quizFile.questions.map((q, i) => (i === index ? { ...q, ...change } : q)) });
const scenario = (change: object) => JSON.stringify({ ...structuresFile, scenarios: [{ ...structuresFile.scenarios[0], ...change }] });
const problem = (change: object) => JSON.stringify({ ...probabilityFile, problems: [{ ...probabilityFile.problems[0], ...change }] });
const { change } = structuresFile.scenarios[0]!;

describe('formats', () => {
  test.each([
    ['unknown field in the file', JSON.stringify({ ...quizFile, note: 1 }), 'unknown field "note".'],
    ['wrong version', JSON.stringify({ ...quizFile, formatVersion: 2 }), '"formatVersion" must be the number 1.'],
    ['no questions', JSON.stringify({ ...quizFile, questions: [] }), '"questions" must be a list that is not empty.'],
    ['unknown field', quiz(0, { hint: 'x' }), 'questions[0] (dummy-01): unknown field "hint".'],
    ['a field of another type', quiz(0, { tolerance: 1 }), 'questions[0] (dummy-01): unknown field "tolerance".'],
    ['unknown type', quiz(0, { type: 'essay' }), 'questions[0] (dummy-01): "type" must be "choice", "number", "text" or "open".'],
    ['an id that exists twice', quiz(1, { id: 'dummy-01' }), 'questions[1] (dummy-01): this id exists twice.'],
    ['an answer that is no option', quiz(0, { answer: 4 }), 'questions[0] (dummy-01): "answer" must be the position of an option, from 0 to 3.'],
    ['three options', quiz(0, { options: ['a', 'b', 'c'] }), 'questions[0] (dummy-01): "options" must be a list of 4 texts.'],
    ['equal options', quiz(0, { options: ['a', 'a', 'b', 'c'] }), 'questions[0] (dummy-01): two options are the same.'],
    ['a number as text', quiz(1, { answer: '25' }), 'questions[1] (dummy-02): "answer" must be a number.'],
    ['a negative tolerance', quiz(1, { tolerance: -1 }), 'questions[1] (dummy-02): "tolerance" must be a number that is not negative.'],
    ['two points', quiz(3, { points: ['a', 'b'] }), 'questions[3] (dummy-04): "points" must be a list of 3 texts.'],
    ['no explanation', quiz(2, { explanation: ' ' }), 'questions[2] (dummy-03): "explanation" must be a text that is not empty.'],
  ])('quiz: %s', (_, text, message) => expect(parseQuiz('q.json', text)).toEqual({ value: null, issues: [{ path: 'q.json', message }] }));

  test.each([
    ['unknown field', scenario({ note: 1 }), 'scenarios[0] (s-dummy): unknown field "note".'],
    ['two points', scenario({ points: ['a', 'b'] }), 'scenarios[0] (s-dummy): "points" must be a list of 3 to 4 texts.'],
    ['no change', scenario({ change: undefined }), 'scenarios[0] (s-dummy): "change" must be an object with "story", "answer" and "points".'],
    ['no points in the change', scenario({ change: { ...change, points: [] } }), 'scenarios[0] (s-dummy), change: "points" must be a list of 1 to 4 texts.'],
    ['a difficulty that does not exist', scenario({ difficulty: 'Huge' }), 'scenarios[0] (s-dummy): "difficulty" must be "Easy", "Medium" or "Hard".'],
  ])('structures: %s', (_, text, message) => expect(parseStructures('s.json', text)).toEqual({ value: null, issues: [{ path: 's.json', message }] }));

  test.each([['a number', 3], ['words', 'three'], ['a division by 0', '1/0'], ['percent', '50%']])('probability: the answer is %s', (_, answer) =>
    expect(parseProbability('p.json', problem({ answer })).issues).toEqual([{ path: 'p.json', message: 'problems[0] (p-dummy-coin): "answer" must be a text with a whole number, a decimal number or a fraction.' }]));

  test('text that is not JSON', () => expect(parseProbability('p.json', '{').issues[0]!.message).toContain('This is not valid JSON'));
});

describe('the folder', () => {
  let root: string;
  beforeEach(async () => { root = await mkdtemp(join(tmpdir(), 'quantdevprep-drills-')); });
  afterEach(() => rm(root, { recursive: true, force: true }));

  test('good files', async () => {
    await writeDrills(root);
    const { sections, scenarios, problems, broken } = await loadDrills(root);
    expect([sections[0]!.questions.length, scenarios.length, problems.length, broken]).toEqual([4, 1, 2, []]);
  });

  test('a broken file is reported, and the others are used', async () => {
    await writeDrills(root, {
      'structures.json': '{}', 'quiz/other.json': JSON.stringify({ ...quizFile, id: 'other' }), 'quiz/wrong-name.json': JSON.stringify({ ...quizFile, questions: [{ ...quizFile.questions[0], id: 'x' }] }), 'quiz/notes.txt': 'x',
    });
    await rm(join(root, 'probability.json'));
    const { sections, broken } = await loadDrills(root);
    expect(sections.map((s) => s.id)).toEqual(['dummy']);
    expect(broken.map((b) => [b.file, b.part])).toEqual([['quiz/notes.txt', 'quiz'], ['quiz/other.json', 'quiz'], ['quiz/wrong-name.json', 'quiz'], ['structures.json', 'structures'], ['probability.json', 'probability']]);
    expect(broken[1]!.issues[0]!.message).toBe('The question dummy-01 is also in quiz/dummy.json.');
  });

  test('no folder means no drills', async () => {
    expect(await loadDrills(join(root, 'none'))).toEqual({ sections: [], scenarios: [], problems: [], broken: [] });
  });
});
