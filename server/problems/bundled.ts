// The problems that come with the repository: problems/<id>/.
import { randomUUID } from 'node:crypto';
import { existsSync } from 'node:fs';
import { mkdir, readdir, readFile, rename, rm, writeFile } from 'node:fs/promises';
import { dirname, join, relative, sep } from 'node:path';
import { parseProblem, type Problem } from './format.ts';
import { decode, type Issue, type ProblemFiles } from './zip.ts';

export interface Bundled {
  problems: Map<string, Problem>;
  /** Folders that are not valid problems. */
  skipped: { folder: string; issues: Issue[] }[];
}

/** Reads every file of a folder as text. */
export async function readTextFiles(folder: string): Promise<{ files: ProblemFiles; unreadable: Issue[] }> {
  const files: ProblemFiles = new Map();
  const unreadable: Issue[] = [];
  for (const entry of await readdir(folder, { recursive: true, withFileTypes: true })) {
    if (entry.isDirectory() || entry.name === '.DS_Store' || entry.name.startsWith('._')) continue;
    const file = join(entry.parentPath, entry.name);
    const path = relative(folder, file).split(sep).join('/');
    const text = entry.isFile() ? decode(await readFile(file)) : null;
    if (!entry.isFile()) unreadable.push({ path, message: 'Only normal files and folders are allowed.' });
    else if (text === null || text.includes('\0')) unreadable.push({ path, message: 'This is not a UTF-8 text file.' });
    // Keep the name, so the file is not also reported as missing.
    files.set(path, text ?? '');
  }
  return { files, unreadable };
}

async function readBundledProblem(root: string, name: string): Promise<{ problem: Problem | null; issues: Issue[] }> {
  const { files, unreadable } = await readTextFiles(join(root, name));
  const { problem, issues } = parseProblem(files);
  if (problem && problem.manifest.id !== name)
    issues.push({ path: 'problem.json', message: `The id is "${problem.manifest.id}", but the folder is named "${name}". They must be the same.` });
  const all = [...unreadable, ...issues];
  return { problem: all.length > 0 ? null : problem, issues: all };
}

/** Reads every folder in `root` and checks its format. Nothing is compiled. Files next to the folders are ignored. */
export async function loadBundled(root: string): Promise<Bundled> {
  const bundled: Bundled = { problems: new Map(), skipped: [] };
  if (!existsSync(root)) return bundled;
  const folders = (await readdir(root, { withFileTypes: true })).filter((e) => e.isDirectory() && !e.name.startsWith('.')).map((e) => e.name).sort();
  for (const folder of folders) {
    const { problem, issues } = await readBundledProblem(root, folder)
      .catch((error: unknown) => ({ problem: null, issues: [{ path: '', message: (error as Error).message }] }));
    if (problem) bundled.problems.set(folder, problem);
    else bundled.skipped.push({ folder, issues });
  }
  return bundled;
}

export const formatIssues = (issues: Issue[], whole: string): string =>
  issues.map(({ path, message }) => `  ${path || whole}: ${message}`).join('\n');

/** Writes a checked problem to root/<id>, in place of an older version. */
export async function writeBundled(root: string, id: string, files: ProblemFiles): Promise<void> {
  const target = join(root, id);
  // Hidden folders are not problems, so an interrupted write is never shown.
  const staging = join(root, `.new-${randomUUID()}`);
  const old = join(root, `.old-${randomUUID()}`);
  try {
    for (const [name, text] of files) {
      const file = join(staging, name);
      if (relative(staging, file).startsWith('..')) throw new Error(`Unsafe path: ${name}`);
      await mkdir(dirname(file), { recursive: true });
      await writeFile(file, text);
    }
    if (existsSync(target)) await rename(target, old);
    try {
      await rename(staging, target);
    } catch (error) {
      if (existsSync(old)) await rename(old, target);
      throw error;
    }
    await rm(old, { recursive: true, force: true });
  } finally {
    await rm(staging, { recursive: true, force: true });
  }
}
