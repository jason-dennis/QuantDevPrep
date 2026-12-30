// The formats of the drills. docs/drills.md describes them.
import type { Issue } from '../problems/zip.ts';
import { parseAnswer } from './answers.ts';

interface QuestionBase { id: string; question: string; explanation: string }
export type Question = QuestionBase & (
  | { type: 'choice'; options: string[]; answer: number }
  | { type: 'number'; answer: number; tolerance: number }
  | { type: 'text'; answer: string }
  | { type: 'open'; points: string[] }
);
export interface QuizSection { id: string; title: string; questions: Question[] }

type Difficulty = 'Easy' | 'Medium' | 'Hard';
export interface Scenario {
  id: string; title: string; difficulty: Difficulty; story: string; operations: string[];
  answer: string; points: string[]; trap: string;
  change: { story: string; answer: string; points: string[] };
}
export interface ProbabilityProblem {
  id: string; topic: string; difficulty: Difficulty; title: string; question: string; hint: string;
  /** A whole number, a decimal number or a fraction. */
  answer: string; tolerance: number; explanation: string;
}

export interface Parsed<T> { value: T | null; issues: Issue[] }
type Fields = Record<string, unknown>;

const DIFFICULTIES = ['Easy', 'Medium', 'Hard'];
const COMMON = ['id', 'type', 'question', 'explanation'];
const QUESTION_FIELDS: Record<Question['type'], string[]> = {
  choice: ['options', 'answer'], number: ['answer', 'tolerance'], text: ['answer'], open: ['points'],
};
const isObject = (value: unknown): value is Fields => typeof value === 'object' && value !== null && !Array.isArray(value);
const isId = (value: unknown): value is string => typeof value === 'string' && value.length <= 64 && /^[a-z0-9]+(-[a-z0-9]+)*$/.test(value);
const isText = (value: unknown): value is string => typeof value === 'string' && value.trim() !== '';

/** Collects everything that is wrong with one object. `where` says which one, for example "questions[3], cpp-04". */
class Checker {
  constructor(private issues: Issue[], private path: string, private where = '') {}

  add(message: string): void {
    this.issues.push({ path: this.path, message: this.where ? `${this.where}: ${message}` : message });
  }
  at(where: string): Checker {
    return new Checker(this.issues, this.path, this.where ? `${this.where}, ${where}` : where);
  }
  fields(data: Fields, allowed: string[]): void {
    for (const key of Object.keys(data)) if (!allowed.includes(key)) this.add(`unknown field "${key}".`);
  }
  texts(data: Fields, keys: string[]): void {
    for (const key of keys) if (!isText(data[key])) this.add(`"${key}" must be a text that is not empty.`);
  }
  list(data: Fields, key: string, least: number, most = least): void {
    const value = data[key];
    if (Array.isArray(value) && value.length >= least && value.length <= most && value.every(isText)) return;
    this.add(`"${key}" must be a list of ${least === most ? least : `${least} to ${most}`} texts.`);
  }
  difficulty(data: Fields): void {
    if (!DIFFICULTIES.includes(data.difficulty as string)) this.add('"difficulty" must be "Easy", "Medium" or "Hard".');
  }
  tolerance(data: Fields): void {
    if (typeof data.tolerance !== 'number' || !Number.isFinite(data.tolerance) || data.tolerance < 0) this.add('"tolerance" must be a number that is not negative.');
  }
}

/** Reads the outer object of a file, and checks every entry of its list. */
function parseFile<T>(path: string, text: string, fields: string[], list: string, check: (entry: Fields, checker: Checker) => void): Parsed<Fields & { entries: T[] }> {
  const issues: Issue[] = [];
  const checker = new Checker(issues, path);
  let data: unknown;
  try {
    data = JSON.parse(text);
  } catch (error) {
    checker.add(`This is not valid JSON: ${(error as Error).message}`);
    return { value: null, issues };
  }
  if (!isObject(data)) {
    checker.add('The file must contain one JSON object.');
    return { value: null, issues };
  }
  checker.fields(data, ['formatVersion', ...fields, list]);
  if (data.formatVersion !== 1) checker.add('"formatVersion" must be the number 1.');
  if (fields.includes('id') && !isId(data.id)) checker.add('"id" must be a slug: lowercase letters, digits and single hyphens.');
  if (fields.includes('title')) checker.texts(data, ['title']);
  const entries = data[list];
  if (!Array.isArray(entries) || entries.length === 0) {
    checker.add(`"${list}" must be a list that is not empty.`);
    return { value: null, issues };
  }
  const seen = new Set<string>();
  entries.forEach((entry: unknown, i) => {
    const here = checker.at(`${list}[${i}]${isObject(entry) && isId(entry.id) ? ` (${entry.id})` : ''}`);
    if (!isObject(entry)) return here.add('must be an object.');
    if (!isId(entry.id)) here.add('"id" must be a slug: lowercase letters, digits and single hyphens.');
    else if (seen.has(entry.id)) here.add('this id exists twice.');
    else seen.add(entry.id);
    check(entry, here);
  });
  return { value: issues.length > 0 ? null : { ...data, entries: entries as T[] }, issues };
}

export function parseQuiz(path: string, text: string): Parsed<QuizSection> {
  const { value, issues } = parseFile<Question>(path, text, ['id', 'title'], 'questions', (q, checker) => {
    const type = q.type as Question['type'];
    checker.texts(q, ['question', 'explanation']);
    if (typeof type !== 'string' || !Object.hasOwn(QUESTION_FIELDS, type)) return checker.add('"type" must be "choice", "number", "text" or "open".');
    checker.fields(q, [...COMMON, ...QUESTION_FIELDS[type]]);
    if (type === 'choice') {
      checker.list(q, 'options', 4);
      const { options, answer } = q;
      if (Array.isArray(options) && new Set(options).size < options.length) checker.add('two options are the same.');
      if (!Number.isInteger(answer) || (answer as number) < 0 || (answer as number) > 3) checker.add('"answer" must be the position of an option, from 0 to 3.');
    } else if (type === 'number') {
      if (typeof q.answer !== 'number' || !Number.isFinite(q.answer)) checker.add('"answer" must be a number.');
      checker.tolerance(q);
    } else if (type === 'text') checker.texts(q, ['answer']);
    else checker.list(q, 'points', 3);
  });
  return { value: value && { id: value.id as string, title: value.title as string, questions: value.entries }, issues };
}

export function parseStructures(path: string, text: string): Parsed<Scenario[]> {
  const { value, issues } = parseFile<Scenario>(path, text, [], 'scenarios', (s, checker) => {
    checker.fields(s, ['id', 'title', 'difficulty', 'story', 'operations', 'answer', 'points', 'trap', 'change']);
    checker.texts(s, ['title', 'story', 'answer', 'trap']);
    checker.difficulty(s);
    checker.list(s, 'operations', 1, 20);
    checker.list(s, 'points', 3, 4);
    if (!isObject(s.change)) return checker.add('"change" must be an object with "story", "answer" and "points".');
    const change = checker.at('change');
    change.fields(s.change, ['story', 'answer', 'points']);
    change.texts(s.change, ['story', 'answer']);
    change.list(s.change, 'points', 1, 4);
  });
  return { value: value && value.entries, issues };
}

export function parseProbability(path: string, text: string): Parsed<ProbabilityProblem[]> {
  const { value, issues } = parseFile<ProbabilityProblem>(path, text, [], 'problems', (p, checker) => {
    checker.fields(p, ['id', 'topic', 'difficulty', 'title', 'question', 'hint', 'answer', 'tolerance', 'explanation']);
    checker.texts(p, ['topic', 'title', 'question', 'hint', 'explanation']);
    checker.difficulty(p);
    checker.tolerance(p);
    if (typeof p.answer !== 'string' || !/^-?\d+(\.\d+|\/\d+)?$/.test(p.answer) || parseAnswer(p.answer) === null)
      checker.add('"answer" must be a text with a whole number, a decimal number or a fraction.');
  });
  return { value: value && value.entries, issues };
}
