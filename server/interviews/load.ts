// The interviews of the repository: interviews/<id>/ and interviews/plan.json. docs/interviews.md describes them.
import { existsSync } from 'node:fs';
import { readFile } from 'node:fs/promises';
import { join } from 'node:path';
import { loadBundled } from '../problems/bundled.ts';
import type { Problem } from '../problems/format.ts';
import type { Issue } from '../problems/zip.ts';

/** Afterwards, every interview is in this category of the problem list. */
export const INTERVIEW_CATEGORY = 'Interview';
const MAX_MINUTES = 600;

export interface PlannedInterview {
  /** Its position in the plan, from 1. */
  number: number;
  minutes: number;
  problem: Problem;
}

export interface LoadedInterviews {
  interviews: PlannedInterview[];
  /** What is wrong, without any id or title, because interviews are secret. */
  errors: string[];
  /** The details, for npm run check-problems with the id. */
  invalid: { number: number; id: string; issues: Issue[] }[];
}

const isObject = (value: unknown): value is Record<string, unknown> => typeof value === 'object' && value !== null && !Array.isArray(value);

/** Checks plan.json. An entry that is wrong is null, so the others keep their numbers. */
export function parsePlan(text: string): { entries: ({ problem: string; minutes: number } | null)[]; issues: string[] } {
  const issues: string[] = [];
  let data: unknown;
  try {
    data = JSON.parse(text);
  } catch {
    // The message of JSON.parse can contain a part of the file, and so an id.
    return { entries: [], issues: ['This is not valid JSON.'] };
  }
  if (!isObject(data)) return { entries: [], issues: ['The file must contain one JSON object.'] };
  for (const key of Object.keys(data)) if (key !== 'formatVersion' && key !== 'interviews') issues.push(`Unknown field "${key}".`);
  if (data.formatVersion !== 1) issues.push('"formatVersion" must be the number 1.');
  if (!Array.isArray(data.interviews)) return { entries: [], issues: [...issues, '"interviews" must be a list.'] };
  const seen = new Map<string, number>();
  const entries = data.interviews.map((entry: unknown, i) => {
    const where = `Interview ${i + 1}`;
    if (!isObject(entry)) {
      issues.push(`${where} must be an object with "problem" and "minutes".`);
      return null;
    }
    const before = issues.length;
    for (const key of Object.keys(entry)) if (key !== 'problem' && key !== 'minutes') issues.push(`${where}: unknown field "${key}".`);
    const { problem, minutes } = entry;
    if (typeof problem !== 'string' || !/^[a-z0-9]+(-[a-z0-9]+)*$/.test(problem)) issues.push(`${where}: "problem" must be the name of a folder.`);
    else if (seen.has(problem)) issues.push(`${where} is the same problem as interview ${seen.get(problem)}.`);
    else seen.set(problem, i + 1);
    if (!Number.isInteger(minutes) || (minutes as number) < 1 || (minutes as number) > MAX_MINUTES)
      issues.push(`${where}: "minutes" must be a whole number from 1 to ${MAX_MINUTES}.`);
    return issues.length === before ? { problem: problem as string, minutes: minutes as number } : null;
  });
  return { entries, issues };
}

/** Reads the plan and every folder. `taken` are the ids of the normal problems. Nothing is compiled. */
export async function loadInterviews(root: string, taken: ReadonlySet<string> = new Set()): Promise<LoadedInterviews> {
  const loaded: LoadedInterviews = { interviews: [], errors: [], invalid: [] };
  if (!existsSync(root)) return loaded;
  const { problems, skipped } = await loadBundled(root);
  const text = await readFile(join(root, 'plan.json'), 'utf8').catch(() => null);
  const { entries, issues } = text === null ? { entries: [], issues: ['This file is missing.'] } : parsePlan(text);
  loaded.errors.push(...issues.map((issue) => `interviews/plan.json: ${issue}`));
  entries.forEach((entry, i) => {
    if (!entry) return;
    const number = i + 1;
    const problem = problems.get(entry.problem);
    const wrong = skipped.find((s) => s.folder === entry.problem);
    if (taken.has(entry.problem)) loaded.errors.push(`Interview ${number} has the same id as a normal problem.`);
    else if (problem) {
      const manifest = { ...problem.manifest, category: INTERVIEW_CATEGORY };
      loaded.interviews.push({ number, minutes: entry.minutes, problem: { ...problem, manifest } });
    } else if (wrong) {
      loaded.errors.push(`Interview ${number} is not a valid problem.`);
      loaded.invalid.push({ number, id: entry.problem, issues: wrong.issues });
    } else loaded.errors.push(`Interview ${number} has no folder.`);
  });
  if (entries.length > 0 || issues.length === 0) {
    const planned = new Set(entries.map((e) => e?.problem));
    const others = [...problems.keys(), ...skipped.map((s) => s.folder)].filter((id) => !planned.has(id)).length;
    // An entry with an error has lost its name, so its folder would be reported twice.
    if (others > 0 && issues.length === 0) loaded.errors.push(`${others} ${others === 1 ? 'folder' : 'folders'} in interviews/ ${others === 1 ? 'is' : 'are'} not in plan.json.`);
  }
  return loaded;
}
