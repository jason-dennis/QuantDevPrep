// The drills of the repository: the JSON files in drills/.
import { existsSync } from 'node:fs';
import { readdir, readFile } from 'node:fs/promises';
import { join } from 'node:path';
import type { Issue } from '../problems/zip.ts';
import { parseProbability, parseQuiz, parseStructures, type Parsed, type ProbabilityProblem, type QuizSection, type Scenario } from './format.ts';

export interface LoadedDrills {
  sections: QuizSection[];
  scenarios: Scenario[];
  problems: ProbabilityProblem[];
  /** Files that are missing or not valid. They are not used. */
  broken: { file: string; part: 'quiz' | 'structures' | 'probability'; issues: Issue[] }[];
}

export const NO_DRILLS: LoadedDrills = { sections: [], scenarios: [], problems: [], broken: [] };

export async function loadDrills(root: string): Promise<LoadedDrills> {
  if (!existsSync(root)) return NO_DRILLS;
  const loaded: LoadedDrills = { sections: [], scenarios: [], problems: [], broken: [] };
  const read = async <T>(file: string, part: LoadedDrills['broken'][number]['part'], parse: (path: string, text: string) => Parsed<T>): Promise<T | null> => {
    const wrong = (message: string): void => { loaded.broken.push({ file, part, issues: [{ path: file, message }] }); };
    const text = await readFile(join(root, file), 'utf8').catch(() => null);
    if (text === null) {
      wrong('This file is missing or cannot be read.');
      return null;
    }
    const { value, issues } = parse(file, text);
    if (issues.length > 0) loaded.broken.push({ file, part, issues });
    return value;
  };

  const names = (await readdir(join(root, 'quiz')).catch(() => [] as string[])).filter((n) => !n.startsWith('.')).sort();
  if (names.length === 0) loaded.broken.push({ file: 'quiz', part: 'quiz', issues: [{ path: 'quiz', message: 'There are no quiz files.' }] });
  const owner = new Map<string, string>();
  for (const name of names) {
    const file = `quiz/${name}`;
    const section = await read(file, 'quiz', (path, text) => {
      if (!name.endsWith('.json')) return { value: null, issues: [{ path, message: 'Unexpected file. Only JSON files belong here.' }] };
      const parsed = parseQuiz(path, text);
      const add = (message: string): void => { parsed.issues.push({ path, message }); };
      if (parsed.value && `${parsed.value.id}.json` !== name) add(`The id is "${parsed.value.id}", but the file is named "${name}". They must be the same.`);
      // The boxes are stored by the id of the question, so it must be unique in all sections.
      for (const { id } of parsed.value?.questions ?? []) if (owner.has(id)) add(`The question ${id} is also in ${owner.get(id)}.`);
      return parsed.issues.length > 0 ? { value: null, issues: parsed.issues } : parsed;
    });
    if (!section) continue;
    for (const { id } of section.questions) owner.set(id, file);
    loaded.sections.push(section);
  }
  loaded.sections.sort((a, b) => a.title.localeCompare(b.title, 'en'));
  loaded.scenarios = await read('structures.json', 'structures', parseStructures) ?? [];
  loaded.problems = await read('probability.json', 'probability', parseProbability) ?? [];
  return loaded;
}
