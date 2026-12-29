// The format of scored challenges. docs/scored-challenges.md describes it.
import type { Issue, ProblemFiles } from '../problems/zip.ts';
import type { Language } from '../runner/types.ts';

export const SET_NAMES = ['practice', 'score', 'final'] as const;
export type SetName = (typeof SET_NAMES)[number];

export interface DaySet {
  seeds: number[];
  /** The average results of the two strategies over all seeds. */
  baseline: number;
  reference: number;
}

export interface Challenge {
  id: string;
  title: string;
  summary: string;
  language: Language;
  difficulty: 'Easy' | 'Medium' | 'Hard';
  /** For one run with all days, without compiling. */
  timeLimitSeconds: number;
  sets: Record<SetName, DaySet>;
  description: string;
  hints: string[];
  /** The files of the simulation, by name. */
  market: Record<string, string>;
  starter: string;
  baseline: string;
  reference: string;
}

export const STRATEGY_FILE: Record<Language, string> = { cpp: 'strategy.h', python: 'strategy.py' };
export const MARKET_FILES: Record<Language, string[]> = { cpp: ['market.h', 'run_day.cpp'], python: ['market.py'] };

const FIELDS = ['formatVersion', 'id', 'title', 'language', 'difficulty', 'summary', 'timeLimitSeconds', 'sets'];
const SET_FIELDS = ['seeds', 'baseline', 'reference'];
const MAX_SECONDS = 600;

const isObject = (value: unknown): value is Record<string, unknown> => typeof value === 'object' && value !== null && !Array.isArray(value);
const isNumber = (value: unknown): value is number => typeof value === 'number' && Number.isFinite(value);

type Settings = Pick<Challenge, 'id' | 'title' | 'summary' | 'language' | 'difficulty' | 'timeLimitSeconds' | 'sets'>;

/** Checks challenge.json. Returns the parts that could be read, even if others are wrong. */
function checkSettings(text: string, add: (message: string) => void): Partial<Settings> {
  let data: unknown;
  try {
    data = JSON.parse(text);
  } catch (error) {
    add(`This is not valid JSON: ${(error as Error).message}`);
    return {};
  }
  if (!isObject(data)) {
    add('The file must contain one JSON object.');
    return {};
  }
  const good: Partial<Settings> = {};
  for (const key of Object.keys(data)) if (!FIELDS.includes(key)) add(`Unknown field "${key}".`);
  if (data.formatVersion !== 1) add('"formatVersion" must be the number 1.');
  if (typeof data.id === 'string' && data.id.length <= 64 && /^[a-z0-9]+(-[a-z0-9]+)*$/.test(data.id)) good.id = data.id;
  else add('"id" must be a slug of at most 64 characters: lowercase letters, digits and single hyphens.');
  for (const [key, limit] of [['title', 100], ['summary', 300]] as const) {
    const value = data[key];
    if (typeof value === 'string' && value.trim() && value.length <= limit && !/[\r\n]/.test(value)) good[key] = value.trim();
    else add(`"${key}" must be one line of text, 1 to ${limit} characters long.`);
  }
  if (data.language === 'cpp' || data.language === 'python') good.language = data.language;
  else add('"language" must be "cpp" or "python".');
  if (good.language === 'python' && good.id !== undefined && !good.id.startsWith('py-')) add('The id of a Python challenge must begin with "py-".');
  if (data.difficulty === 'Easy' || data.difficulty === 'Medium' || data.difficulty === 'Hard') good.difficulty = data.difficulty;
  else add('"difficulty" must be "Easy", "Medium" or "Hard".');
  if (isNumber(data.timeLimitSeconds) && data.timeLimitSeconds > 0 && data.timeLimitSeconds <= MAX_SECONDS) good.timeLimitSeconds = data.timeLimitSeconds;
  else add(`"timeLimitSeconds" must be a number greater than 0 and at most ${MAX_SECONDS}.`);

  const { sets } = data;
  if (!isObject(sets)) {
    add('"sets" must be an object with "practice", "score" and "final".');
    return good;
  }
  for (const key of Object.keys(sets)) if (!(SET_NAMES as readonly string[]).includes(key)) add(`Unknown field "sets.${key}".`);
  const found: Partial<Record<SetName, DaySet>> = {};
  const owner = new Map<number, SetName>();
  for (const name of SET_NAMES) {
    const set = sets[name];
    if (!isObject(set)) {
      add(`"sets.${name}" must be an object with "seeds", "baseline" and "reference".`);
      continue;
    }
    for (const key of Object.keys(set)) if (!SET_FIELDS.includes(key)) add(`Unknown field "sets.${name}.${key}".`);
    const { seeds, baseline, reference } = set;
    const goodSeeds = Array.isArray(seeds) && seeds.length > 0 && seeds.every((s) => Number.isSafeInteger(s) && (s as number) >= 0);
    if (!goodSeeds) add(`"sets.${name}.seeds" must be a list of at least one whole number. No number is negative.`);
    else {
      for (const seed of seeds as number[]) {
        const other = owner.get(seed);
        if (other === name) add(`The seed ${seed} is twice in "sets.${name}".`);
        else if (other) add(`The seed ${seed} is in "sets.${other}" and in "sets.${name}". A day may belong to only one set.`);
        else owner.set(seed, name);
      }
    }
    for (const [key, value] of [['baseline', baseline], ['reference', reference]] as const)
      if (!isNumber(value)) add(`"sets.${name}.${key}" must be a number.`);
    if (!isNumber(baseline) || !isNumber(reference)) continue;
    if (reference <= baseline) add(`"sets.${name}.reference" must be larger than "sets.${name}.baseline".`);
    else if (goodSeeds) found[name] = { seeds: seeds as number[], baseline, reference };
  }
  if (found.practice && found.score && found.final) good.sets = { practice: found.practice, score: found.score, final: found.final };
  return good;
}

/** Checks a whole challenge folder and reports everything that is wrong with it. */
export function parseChallenge(files: ProblemFiles): { challenge: Challenge | null; issues: Issue[] } {
  const issues: Issue[] = [];
  const add = (path: string, message: string): void => { issues.push({ path, message }); };
  const known = new Set<string>();
  const required = (path: string): string => {
    known.add(path);
    const text = files.get(path);
    if (text === undefined) add(path, 'This file is missing.');
    else if (!text.trim()) add(path, 'This file is empty.');
    return text ?? '';
  };

  const json = required('challenge.json');
  const settings = json.trim() ? checkSettings(json, (message) => add('challenge.json', message)) : {};
  // Without a readable language, the files tell it, so that the other messages make sense.
  const language = settings.language ?? (files.has('market/market.py') ? 'python' : 'cpp');
  const strategy = STRATEGY_FILE[language];
  const description = required('description.md');
  const market = Object.fromEntries(MARKET_FILES[language].map((name) => [name, required(`market/${name}`)]));
  const starter = required(`starter/${strategy}`);
  const baseline = required(`baseline/${strategy}`);
  const reference = required(`solution/${strategy}`);
  const hints = [required('hints/1.md')];
  const numbers = [...files.keys()].map((path) => Number(/^hints\/([1-9]\d*)\.md$/.exec(path)?.[1] ?? 0));
  for (let n = 2; n <= Math.max(...numbers, 1) && n <= 99; n++) hints.push(required(`hints/${n}.md`));
  for (const path of files.keys()) if (!known.has(path)) add(path, 'Unexpected file. Check its name and folder, or remove it.');

  if (issues.length > 0) return { challenge: null, issues };
  return { challenge: { ...(settings as Settings), description, hints, market, starter, baseline, reference }, issues };
}

/** 0 is the simple strategy, and 100 the reference. There is no upper limit. */
export const toPoints = (result: number, { baseline, reference }: DaySet): number =>
  Math.max(0, (100 * (result - baseline)) / (reference - baseline));
