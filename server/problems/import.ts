import type { JobQueue } from '../runner/queue.ts';
import type { ToolchainResult } from '../runner/toolchain.ts';
import type { Limits, SanitizerName } from '../runner/types.ts';
import { parseProblem, type Problem } from './format.ts';
import type { ProblemStore } from './store.ts';
import { verifyProblem, type VerificationFailure, type VerificationProgress } from './verify.ts';
import { readZip, type Issue, type ProblemFiles } from './zip.ts';

export type ImportState =
  | { step: 'checking' }
  | { step: 'invalid'; issues: Issue[] }
  /** The id is taken. Nothing happens until the user decides. */
  | { step: 'exists'; id: string; title: string; published: string | null; bundled: boolean; draft: string | null }
  | { step: 'verifying'; id: string; title: string; stageTitles: string[]; progress: VerificationProgress | null }
  | { step: 'failed'; id: string; title: string; failure: VerificationFailure }
  | { step: 'ready'; id: string; title: string; notChecked: SanitizerName[] }
  | { step: 'cancelled' }
  /** Something other than the zip is wrong, for example no compiler. */
  | { step: 'error'; message: string };

export interface ImportServices {
  store: ProblemStore;
  queue: JobQueue;
  /** Looking for a compiler takes a few seconds, so this may still be pending. */
  toolchain: ToolchainResult | Promise<ToolchainResult>;
  limits?: Partial<Limits>;
}

/** One zip on its way to becoming a draft. */
export class ImportJob {
  state: ImportState = { step: 'checking' };
  private listeners = new Set<(state: ImportState) => void>();
  private waiting: { problem: Problem; files: ProblemFiles } | null = null;

  constructor(private services: ImportServices) {}

  subscribe(listener: (state: ImportState) => void): () => void {
    this.listeners.add(listener);
    return () => this.listeners.delete(listener);
  }

  private set(state: ImportState): void {
    this.state = state;
    for (const listener of this.listeners) listener(state);
  }

  private async guard(work: () => Promise<void>): Promise<ImportState> {
    try {
      await work();
    } catch (error) {
      this.set({ step: 'error', message: error instanceof Error ? error.message : String(error) });
    }
    return this.state;
  }

  /** Checks the zip. Verifies it too, unless the id is already taken. */
  start(zip: Buffer): Promise<ImportState> {
    return this.guard(async () => {
      const read = await readZip(zip);
      // A zip that cannot be read has no files whose absence is worth reporting.
      if (read.files.size === 0 && read.issues.length > 0) return this.set({ step: 'invalid', issues: read.issues });
      const { problem, issues } = parseProblem(read.files);
      const all = [...read.issues, ...issues];
      if (!problem || all.length > 0) return this.set({ step: 'invalid', issues: all });

      const { id, title } = problem.manifest;
      const { store } = this.services;
      const titleOf = async (place: 'problems' | 'drafts'): Promise<string | null> =>
        store.has(place, id) ? (await store.load(place, id).catch(() => null))?.manifest.title ?? id : null;
      const [published, draft] = [await titleOf('problems'), await titleOf('drafts')];
      if (published !== null || draft !== null) {
        this.waiting = { problem, files: read.files };
        return this.set({ step: 'exists', id, title, published, bundled: store.usesBundled(id), draft });
      }
      await this.verify(problem, read.files);
    });
  }

  /** Answers "exists". Replacing a published problem still needs a publish. */
  decide(answer: 'replace' | 'cancel'): Promise<ImportState> {
    return this.guard(async () => {
      const { waiting } = this;
      if (!waiting) throw new Error('This import is not waiting for a decision.');
      this.waiting = null;
      if (answer === 'cancel') this.set({ step: 'cancelled' });
      else await this.verify(waiting.problem, waiting.files);
    });
  }

  private async verify(problem: Problem, files: ProblemFiles): Promise<void> {
    const { store, queue, limits } = this.services;
    const { id, title } = problem.manifest;
    const stageTitles = problem.manifest.stages.map((s) => s.title);
    this.set({ step: 'verifying', id, title, stageTitles, progress: null });
    const toolchain = await this.services.toolchain;
    if (!toolchain.ok) return this.set({ step: 'error', message: toolchain.message });
    const result = await verifyProblem(problem, toolchain.toolchain, queue,
      (progress) => this.set({ step: 'verifying', id, title, stageTitles, progress }), limits);
    if (!result.ok) return this.set({ step: 'failed', id, title, failure: result.failure });
    await store.saveDraft(problem, files, result.verification);
    this.set({ step: 'ready', id, title, notChecked: result.verification.notChecked });
  }
}
