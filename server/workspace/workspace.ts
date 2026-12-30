import { createHash, randomUUID } from 'node:crypto';
import { addActivity, type Db } from '../db.ts';
import type { Interviews, RunningInterview } from '../interviews/interviews.ts';
import { Live } from '../live.ts';
import { testNames, type Problem } from '../problems/format.ts';
import type { ProblemStore } from '../problems/store.ts';
import { stageSpec } from '../problems/verify.ts';
import { RequestError } from '../request-error.ts';
import type { JobQueue } from '../runner/queue.ts';
import { findRunner, type Environments } from '../runner/languages.ts';
import { TEST_FILES, type JobKind, type JobResult, type Language, type Limits, type ProgressEvent, type StepName } from '../runner/types.ts';
import { toView, type RunView } from './view.ts';

export interface DiagramClass { id: number; x: number; y: number; name: string; fields: string; methods: string }
export interface DiagramLine { from: number; to: number; kind: 'inheritance' | 'composition' }
export interface Diagram { classes: DiagramClass[]; lines: DiagramLine[] }
export interface Notes { text: string; diagram: Diagram }

export interface BenchBest { submission: number; p50Ns: number; p99Ns: number; opsPerSecond: number }

/** Everything the workspace shows. Only the current and passed stages have content. */
export interface WorkspaceView {
  id: string;
  language: Language;
  title: string;
  category: string;
  difficulty: string;
  description: string;
  mode: 'single' | 'multi';
  /** The stage being worked on, from 1. It stays at the last stage once that has passed. */
  stage: number;
  stagesPassed: number;
  /** null for a locked stage. */
  stages: ({ title: string; description: string } | null)[];
  files: { path: string; content: string; readOnly: boolean }[];
  visibleTests: string[];
  totalTests: number;
  hints: string[];
  totalHints: number;
  hasBench: boolean;
  best: BenchBest | null;
  notes: Notes;
  /** A run that is still going, or whose result still belongs to this stage. */
  run: string | null;
  /** Set while this is a running interview. It has no hints and no solution then. */
  interview: RunningInterview | null;
}

export interface FinishedRun extends RunView {
  stage: number;
  /** Set for Submit. */
  submission: number | null;
  previousBest: BenchBest | null;
}
export type RunState =
  | { step: 'running'; kind: JobKind; stage: number; steps: Partial<Record<StepName, ProgressEvent>> }
  | { step: 'done'; kind: JobKind; stage: number; result: FinishedRun }
  | { step: 'error'; kind: JobKind; stage: number; message: string };

export class Run extends Live<RunState> {
  readonly id = randomUUID();

  constructor(readonly problemId: string, kind: JobKind, stage: number) {
    super({ step: 'running', kind, stage, steps: {} });
  }
}

export interface WorkspaceServices extends Environments {
  db: Db;
  store: ProblemStore;
  interviews: Interviews;
  queue: JobQueue;
  limits?: Partial<Limits>;
}

const now = (): string => new Date().toISOString();

/** The user's work on published problems. */
export class Workspaces {
  /** The latest run of each problem. */
  private runs = new Map<string, Run>();

  constructor(private services: WorkspaceServices) {}

  private async load(id: string): Promise<Problem> {
    const problem = await this.services.store.load('problems', id);
    if (!problem) throw new RequestError(404, 'There is no problem with this id.');
    return problem;
  }

  private stagesPassed(problem: Problem): number {
    const row = this.services.db.prepare('SELECT stages_passed AS passed FROM progress WHERE problem_id = ?')
      .get(problem.manifest.id) as { passed: number } | undefined;
    // A new version of the problem can have fewer stages.
    return Math.min(row?.passed ?? 0, problem.stages.length);
  }

  private currentStage(problem: Problem): number {
    return Math.min(this.stagesPassed(problem) + 1, problem.stages.length);
  }

  /** The user's version of every editable file. */
  private code(problem: Problem): Record<string, string> {
    const { id, readOnly } = problem.manifest;
    const saved = new Map((this.services.db.prepare('SELECT path, content FROM code WHERE problem_id = ?').all(id) as
      { path: string; content: string }[]).map((r) => [r.path, r.content]));
    return Object.fromEntries(Object.entries(problem.starter).filter(([path]) => !readOnly.includes(path))
      .map(([path, content]) => [path, saved.get(path) ?? content]));
  }

  private shownHints(problem: Problem, stage: number): number {
    const row = this.services.db.prepare('SELECT shown FROM hints WHERE problem_id = ? AND stage = ?')
      .get(problem.manifest.id, stage) as { shown: number } | undefined;
    return Math.min(row?.shown ?? 0, problem.stages[stage - 1]!.hints.length);
  }

  private benchHash(problem: Problem, stage: number): string | null {
    const { bench } = problem.stages[stage - 1]!;
    if (bench === undefined || !problem.manifest.checks.benchmark) return null;
    // The helpers can change what is measured too.
    return createHash('sha256').update(JSON.stringify([bench, Object.entries(problem.support).sort()])).digest('hex');
  }

  private best(problem: Problem, stage: number): BenchBest | null {
    return (this.services.db.prepare(`
      SELECT id AS submission, p50_ns AS p50Ns, p99_ns AS p99Ns, ops_per_second AS opsPerSecond FROM submissions
      WHERE problem_id = ? AND stage = ? AND bench_hash = ? AND p50_ns IS NOT NULL ORDER BY p50_ns, p99_ns, id LIMIT 1`)
      .get(problem.manifest.id, stage, this.benchHash(problem, stage)) as BenchBest | undefined) ?? null;
  }

  private start(id: string): void {
    this.services.db.prepare('INSERT INTO progress (problem_id, updated_at) VALUES (?, ?) ON CONFLICT DO NOTHING').run(id, now());
  }

  async view(id: string): Promise<WorkspaceView> {
    const problem = await this.load(id);
    const { manifest: m } = problem;
    const stagesPassed = this.stagesPassed(problem);
    const stage = this.currentStage(problem);
    const current = problem.stages[stage - 1]!;
    const code = this.code(problem);
    const notes = this.services.db.prepare('SELECT text, diagram FROM notes WHERE problem_id = ?').get(id) as
      { text: string; diagram: string } | undefined;
    const run = this.runs.get(id);
    const { state } = run ?? {};
    const keepRun = state && (state.step === 'running' ||
      (state.stage === stage && !(state.step === 'done' && state.kind === 'submit' && state.result.passed)));
    const visibleTests = testNames(current.visibleTests, m.language);
    const interview = this.services.interviews.runningFor(id);
    return {
      id, language: m.language, title: m.title, category: m.category, difficulty: m.difficulty, description: m.description ?? '', mode: m.mode,
      stage, stagesPassed,
      stages: problem.stages.map((s, i) => (i < stage ? { title: s.title, description: s.description } : null)),
      files: [
        ...Object.keys(problem.starter).sort((a, b) => a.localeCompare(b, 'en')).map((path) => ({
          path, content: code[path] ?? problem.starter[path]!, readOnly: !Object.hasOwn(code, path),
        })),
        { path: TEST_FILES[m.language].visible, content: current.visibleTests, readOnly: true },
      ],
      visibleTests, totalTests: visibleTests.length + testNames(current.hiddenTests ?? '', m.language).length,
      hints: interview ? [] : current.hints.slice(0, this.shownHints(problem, stage)), totalHints: interview ? 0 : current.hints.length,
      hasBench: this.benchHash(problem, stage) !== null, best: this.best(problem, stage),
      notes: notes ? { text: notes.text, diagram: JSON.parse(notes.diagram) as Diagram } : { text: '', diagram: { classes: [], lines: [] } },
      run: keepRun ? run!.id : null, interview,
    };
  }

  private save(problem: Problem, files: Record<string, string>): void {
    const { id, language, readOnly } = problem.manifest;
    for (const path of Object.keys(files)) {
      if (readOnly.includes(path) || path === TEST_FILES[language].visible) throw new RequestError(403, `${path} is read-only.`);
      if (!Object.hasOwn(problem.starter, path)) throw new RequestError(400, `${path} is not a file of this problem. Reload the page.`);
    }
    const { db } = this.services;
    db.transaction(() => {
      // The whole project is kept from the first edit on, so that a new version
      // of the starter files cannot change half of the code in progress.
      const keep = db.prepare('INSERT INTO code (problem_id, path, content, updated_at) VALUES (?, ?, ?, ?) ON CONFLICT DO NOTHING');
      const write = db.prepare(`INSERT INTO code (problem_id, path, content, updated_at) VALUES (?, ?, ?, ?)
        ON CONFLICT DO UPDATE SET content = excluded.content, updated_at = excluded.updated_at`);
      const time = now();
      if (Object.keys(files).length > 0)
        for (const [path, content] of Object.entries(this.code(problem))) keep.run(id, path, content, time);
      for (const [path, content] of Object.entries(files)) write.run(id, path, content, time);
      this.start(id);
    }).immediate();
  }

  async saveCode(id: string, files: Record<string, string>): Promise<void> {
    this.save(await this.load(id), files);
  }

  async saveNotes(id: string, { text, diagram }: Notes): Promise<void> {
    await this.load(id);
    this.services.db.prepare(`INSERT INTO notes (problem_id, text, diagram, updated_at) VALUES (?, ?, ?, ?)
      ON CONFLICT DO UPDATE SET text = excluded.text, diagram = excluded.diagram, updated_at = excluded.updated_at`)
      .run(id, text, JSON.stringify(diagram), now());
  }

  /** Reveals hints up to `count`, but only one more than before. */
  async showHint(id: string, stage: number, count: number): Promise<string[]> {
    const problem = await this.load(id);
    this.checkNoInterview(id);
    this.checkStage(problem, stage);
    const { hints } = problem.stages[stage - 1]!;
    const shown = this.shownHints(problem, stage);
    if (count > Math.min(shown + 1, hints.length)) throw new RequestError(409, 'Hints are revealed one at a time.');
    if (count > shown) {
      this.services.db.prepare(`INSERT INTO hints (problem_id, stage, shown) VALUES (?, ?, ?)
        ON CONFLICT DO UPDATE SET shown = excluded.shown`).run(id, stage, count);
      this.start(id);
    }
    return hints.slice(0, Math.max(shown, count));
  }

  async solution(id: string, stage: number): Promise<{ path: string; content: string }[]> {
    const problem = await this.load(id);
    this.checkNoInterview(id);
    this.checkStage(problem, stage);
    return Object.entries(problem.stages[stage - 1]!.solution).map(([path, content]) => ({ path, content }))
      .sort((a, b) => a.path.localeCompare(b.path, 'en'));
  }

  private checkNoInterview(id: string): void {
    if (this.services.interviews.isRunning(id)) throw new RequestError(403, 'There are no hints and no solution during an interview.');
  }

  private checkStage(problem: Problem, stage: number): void {
    if (stage > this.currentStage(problem)) throw new RequestError(403, 'This stage is still locked.');
  }

  run(runId: string): Run | undefined {
    return [...this.runs.values()].find((r) => r.id === runId);
  }

  isRunning(id: string): boolean {
    return this.runs.get(id)?.state.step === 'running';
  }

  /** Forgets the last result, because it belongs to an older version. */
  forgetRun(id: string): void {
    this.runs.delete(id);
  }

  /** Saves the code and starts a job with exactly that code. */
  async startRun(id: string, kind: JobKind, files: Record<string, string>): Promise<Run> {
    const { interviews } = this.services;
    const sentAt = interviews.time();
    const problem = await this.load(id);
    if (this.isRunning(id)) throw new RequestError(409, 'This problem is already running. Wait until it is finished.');
    this.save(problem, files);
    const run = new Run(id, kind, this.currentStage(problem));
    this.runs.set(id, run);
    const code = this.code(problem);
    const counted = kind === 'submit' ? interviews.submitted(id, run.state.stage, code, sentAt) : null;
    void this.execute(run, problem, kind, run.state.stage, code, counted);
    return run;
  }

  /** Tests what was submitted during an interview before the app was stopped. */
  async resume(): Promise<void> {
    const { interviews } = this.services;
    for (const { id, problemId, stage, files } of interviews.untested()) {
      const problem = await this.services.store.load('problems', problemId).catch(() => null);
      if (!problem || stage > problem.stages.length || this.isRunning(problemId)) {
        interviews.forget(id);
        continue;
      }
      const run = new Run(problemId, 'submit', stage);
      this.runs.set(problemId, run);
      await this.execute(run, problem, 'submit', stage, files, id);
    }
  }

  private async execute(run: Run, problem: Problem, kind: JobKind, stage: number, code: Record<string, string>, counted: number | null): Promise<void> {
    const { interviews, queue, limits = {} } = this.services;
    try {
      const found = await findRunner(problem.manifest.language, this.services);
      if (!found.ok) throw new Error(found.message);
      const spec = stageSpec(problem, stage - 1, code);
      let steps: Partial<Record<StepName, ProgressEvent>> = {};
      const result = await queue.add(() => found.runner.run(spec, kind, (event) => {
        steps = { ...steps, [event.step]: event };
        run.set({ step: 'running', kind, stage, steps });
      }, limits));
      const view = toView(result, spec.visibleTests);
      const previousBest = kind === 'submit' ? this.best(problem, stage) : null;
      const submission = kind === 'submit' ? this.submit(problem, stage, spec.files, result, view, counted) : null;
      run.set({ step: 'done', kind, stage, result: { ...view, stage, submission, previousBest } });
    } catch (error) {
      if (counted !== null) interviews.forget(counted);
      run.set({ step: 'error', kind, stage, message: error instanceof Error ? error.message : String(error) });
    }
  }

  /** Records a submission and unlocks the next stage if it passed. */
  private submit(problem: Problem, stage: number, files: Record<string, string>, result: JobResult, view: RunView, counted: number | null): number {
    const { db } = this.services;
    const { id, title, language } = problem.manifest;
    const metrics = result.bench?.metrics;
    const tests = problem.stages[stage - 1]!;
    return db.transaction(() => {
      if (counted !== null) this.services.interviews.tested(counted, result.passed);
      const { lastInsertRowid } = db.prepare(`INSERT INTO submissions
        (problem_id, language, problem_title, stage, stage_title, created_at, outcome, tests_passed, tests_total, p50_ns, p99_ns, ops_per_second, bench_hash, files, result)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`).run(
        id, language, title, stage, tests.title, now(), result.passed ? 'passed' : 'failed',
        result.tests.filter((t) => t.status === 'passed').length,
        // Nothing is listed when the build fails, but the stage still has its tests.
        result.tests.length || testNames(tests.visibleTests, language).length + testNames(tests.hiddenTests ?? '', language).length,
        metrics?.p50Ns ?? null, metrics?.p99Ns ?? null, metrics?.opsPerSecond ?? null,
        metrics ? this.benchHash(problem, stage) : null, JSON.stringify(files), JSON.stringify(view),
      );
      if (result.passed && this.stagesPassed(problem) < stage) {
        db.prepare('UPDATE progress SET stages_passed = ?, updated_at = ? WHERE problem_id = ?').run(stage, now(), id);
        addActivity(db, language, stage === problem.stages.length ? 'solved' : 'stage_passed', id, title, stage);
      }
      return Number(lastInsertRowid);
    }).immediate();
  }
}
