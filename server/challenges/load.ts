// The trading challenges of the repository: challenges/<id>/.
import { existsSync } from 'node:fs';
import { readdir } from 'node:fs/promises';
import { join } from 'node:path';
import { readTextFiles } from '../problems/bundled.ts';
import type { Issue } from '../problems/zip.ts';
import { parseChallenge, type Challenge } from './format.ts';

export interface LoadedChallenges {
  challenges: Map<string, Challenge>;
  /** Folders that are not valid challenges. */
  skipped: { folder: string; issues: Issue[] }[];
}

async function readChallenge(root: string, name: string): Promise<{ challenge: Challenge | null; issues: Issue[] }> {
  const { files, unreadable } = await readTextFiles(join(root, name));
  const { challenge, issues } = parseChallenge(files);
  if (challenge && challenge.id !== name)
    issues.push({ path: 'challenge.json', message: `The id is "${challenge.id}", but the folder is named "${name}". They must be the same.` });
  const all = [...unreadable, ...issues];
  return { challenge: all.length > 0 ? null : challenge, issues: all };
}

/** Reads every folder in `root` and checks its format. Nothing is run. Files next to the folders are ignored. */
export async function loadChallenges(root: string): Promise<LoadedChallenges> {
  const loaded: LoadedChallenges = { challenges: new Map(), skipped: [] };
  if (!existsSync(root)) return loaded;
  const folders = (await readdir(root, { withFileTypes: true })).filter((e) => e.isDirectory() && !e.name.startsWith('.')).map((e) => e.name).sort();
  for (const folder of folders) {
    const { challenge, issues } = await readChallenge(root, folder)
      .catch((error: unknown) => ({ challenge: null, issues: [{ path: '', message: (error as Error).message }] }));
    if (challenge) loaded.challenges.set(folder, challenge);
    else loaded.skipped.push({ folder, issues });
  }
  return loaded;
}
