import { randomUUID } from 'node:crypto';
import { existsSync } from 'node:fs';
import { mkdir, readdir, readFile, rename, rm, stat, writeFile } from 'node:fs/promises';
import { dirname, join, relative } from 'node:path';
import { addActivity, type Db } from '../db.ts';
import { parseProblem, type Problem } from './format.ts';
import type { Language } from '../runner/types.ts';
import type { Verification } from './verify.ts';
import type { ProblemFiles } from './zip.ts';

/** Written next to problem.json. Imports cannot contain it, because it is not part of the format. */
const VERIFICATION = '.verification.json';
const DAY = 24 * 60 * 60 * 1000;

export interface StoredProblem extends Problem {
  verification: Verification;
}
export type Place = 'problems' | 'drafts';

/**
 * Problems and drafts as normal folders in the data folder:
 *   problems/<id>/   imported and published
 *   drafts/<id>/     verified, waiting to be published
 *   staging/         being written, moved into place when complete
 *   replaced/<id>/   the old version, only while a replacement is published
 *
 * The bundled problems of the repository are published too. They were read at
 * startup and are never written. An imported problem with the same id is used
 * instead of the bundled one.
 */
export class ProblemStore {
  constructor(
    readonly dataDir: string, private db: Db, private bundled: ReadonlyMap<string, Problem> = new Map(),
    /** Interviews are closed before their start, and not in any list before their end. */
    private access: (id: string) => 'closed' | 'running' | 'open' = () => 'open',
  ) {}

  private path(...parts: string[]): string {
    return join(this.dataDir, ...parts);
  }

  private folder(place: Place, id: string): string {
    // The id becomes part of a path, so it is never trusted here.
    if (!/^[a-z0-9]+(-[a-z0-9]+)*$/.test(id)) throw new Error(`Invalid problem id: ${id}`);
    return this.path(place, id);
  }

  /** Prepares the folders and finishes or undoes a publish that was interrupted. */
  async open(): Promise<void> {
    for (const name of ['problems', 'drafts', 'staging', 'replaced'])
      await mkdir(this.path(name), { recursive: true });
    for (const id of await readdir(this.path('replaced'))) {
      if (existsSync(this.path('problems', id))) await rm(this.path('replaced', id), { recursive: true, force: true });
      else await rename(this.path('replaced', id), this.path('problems', id));
    }
    // Only old leftovers: another process may be importing right now.
    for (const name of await readdir(this.path('staging'))) {
      const info = await stat(this.path('staging', name)).catch(() => null);
      if (info && Date.now() - info.mtimeMs > DAY) await rm(this.path('staging', name), { recursive: true, force: true });
    }
  }

  has(place: Place, id: string): boolean {
    return existsSync(this.folder(place, id)) || (place === 'problems' && this.bundled.has(id) && this.access(id) === 'open');
  }

  /** Whether there is an imported problem with this id. */
  isOwn(id: string): boolean {
    return existsSync(this.folder('problems', id));
  }

  /** Whether the id belongs to an interview that is not over. */
  isReserved(id: string): boolean {
    return this.bundled.has(id) && this.access(id) !== 'open';
  }

  /** Whether the published version is the one from the repository. */
  usesBundled(id: string): boolean {
    return this.bundled.has(id) && !existsSync(this.folder('problems', id));
  }

  /** The language that an id already belongs to: of its problem or draft, or of old submissions. */
  async languageOf(id: string): Promise<Language | null> {
    for (const place of ['problems', 'drafts'] as const) {
      const problem = await this.load(place, id).catch(() => null);
      if (problem) return problem.manifest.language;
    }
    const row = this.db.prepare('SELECT language FROM submissions WHERE problem_id = ? ORDER BY id DESC LIMIT 1').get(id) as { language: Language } | undefined;
    return row?.language ?? null;
  }

  async load(place: 'drafts', id: string): Promise<StoredProblem | null>;
  async load(place: Place, id: string): Promise<Problem | null>;
  async load(place: Place, id: string): Promise<Problem | null> {
    const folder = this.folder(place, id);
    if (!existsSync(folder)) return (place === 'problems' && this.access(id) !== 'closed' && this.bundled.get(id)) || null;
    const files: ProblemFiles = new Map();
    for (const entry of await readdir(folder, { recursive: true, withFileTypes: true })) {
      if (!entry.isFile() || entry.name === '.DS_Store') continue;
      const file = join(entry.parentPath, entry.name);
      files.set(relative(folder, file), await readFile(file, 'utf8'));
    }
    const verification = files.get(VERIFICATION);
    files.delete(VERIFICATION);
    const { problem, issues } = parseProblem(files);
    if (!problem || problem.manifest.id !== id || verification === undefined) {
      const why = issues[0] ? `${issues[0].path}: ${issues[0].message}` : 'its files do not belong together';
      throw new Error(`The folder ${folder} was changed and cannot be read (${why}). Import the problem again.`);
    }
    const stored: StoredProblem = { ...problem, verification: JSON.parse(verification) as Verification };
    return stored;
  }

  /** Every readable problem, sorted by title. Damaged folders are listed separately. */
  async list(place: Place): Promise<{ problems: Problem[]; errors: string[] }> {
    const errors: string[] = [];
    const entries = (await readdir(this.path(place), { withFileTypes: true })).filter((e) => e.isDirectory());
    const own = new Set(entries.map((e) => e.name));
    const problems = place === 'problems' ? [...this.bundled].filter(([id]) => !own.has(id) && this.access(id) === 'open').map(([, problem]) => problem) : [];
    for (const entry of entries) {
      try {
        const problem = await this.load(place, entry.name);
        if (problem) problems.push(problem);
      } catch (error) {
        errors.push((error as Error).message);
      }
    }
    problems.sort((a, b) => a.manifest.title.localeCompare(b.manifest.title, 'en'));
    return { problems, errors };
  }

  /** Saves a verified import as a draft. An older draft with this id is replaced. */
  async saveDraft(problem: Problem, files: ProblemFiles, verification: Verification): Promise<void> {
    const { id, title, language } = problem.manifest;
    const staging = this.path('staging', randomUUID());
    try {
      for (const [name, text] of [...files, [VERIFICATION, JSON.stringify(verification, null, 2)] as const]) {
        const target = join(staging, name);
        if (relative(staging, target).startsWith('..')) throw new Error(`Unsafe path: ${name}`);
        await mkdir(dirname(target), { recursive: true });
        await writeFile(target, text);
      }
      await this.discardDraft(id);
      await rename(staging, this.folder('drafts', id));
    } finally {
      await rm(staging, { recursive: true, force: true });
    }
    addActivity(this.db, language, 'draft', id, title);
  }

  async discardDraft(id: string): Promise<void> {
    await rm(this.folder('drafts', id), { recursive: true, force: true });
  }

  /**
   * Moves a draft into the published problems. Only the problem folder changes:
   * submissions, notes, code and progress are in the database under the same id.
   */
  async publish(id: string): Promise<void> {
    const draft = this.folder('drafts', id);
    const target = this.folder('problems', id);
    const old = this.path('replaced', id);
    if (!existsSync(draft)) throw new Error('There is no draft with this id.');
    await rm(old, { recursive: true, force: true });
    if (existsSync(target)) await rename(target, old);
    try {
      await rename(draft, target);
    } catch (error) {
      if (existsSync(old)) await rename(old, target);
      throw error;
    }
    await rm(old, { recursive: true, force: true });
  }
}
