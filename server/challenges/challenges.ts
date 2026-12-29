// The user's work on trading challenges, and what the browser may see of it.
// For score and final runs, only the points, the average result, the time and
// errors leave this file. The seeds and baseline/ never do.
import { randomUUID } from 'node:crypto';
import type { Db } from '../db.ts';
import { Live } from '../live.ts';
import type { Environments } from '../runner/languages.ts';
import type { JobQueue } from '../runner/queue.ts';
import type { Language, Limits, ProgressEvent, StepName } from '../runner/types.ts';
import type { RunView } from '../workspace/view.ts';
import { RequestError } from '../workspace/workspace.ts';
import { STRATEGY_FILE, type Challenge, type SetName } from './format.ts';
import type { LoadedChallenges } from './load.ts';
import { findTools, type Day } from './project.ts';
import { runChallenge, type ChallengeResult, type DaySanitizers } from './run.ts';

export interface ChallengeRow {
  id: string;
  language: Language;
  title: string;
  summary: string;
  difficulty: Challenge['difficulty'];
  /** Points, or null if there are none yet. */
  bestScore: number | null;
  finalScore: number | null;
}

export interface ChallengeList {
  challenges: ChallengeRow[];
  /** Folders that could not be read. */
  errors: string[];
}

export interface ScoredRow {
  id: number;
  kind: 'score' | 'final';
  /** ISO time. */
  date: string;
  /** These two are null after an error. */
  points: number | null;
  result: number | null;
  /** null if the strategy did not build. */
  ms: number | null;
  error: string;
}

export interface ChallengeView {
  id: string;
  language: Language;
  title: string;
  difficulty: Challenge['difficulty'];
  description: string;
  timeLimitSeconds: number;
  /** The strategy first, then the market. */
  files: { path: string; content: string; readOnly: boolean }[];
  starter: string;
  hints: string[];
  totalHints: number;
  /** All score and final runs, newest first. */
  history: ScoredRow[];
  /** The points of the last practice run that had some, since the app was started. */
  practicePoints: number | null;
  /** The last run. */
  run: string | null;
}

export interface PracticeResult {
  compile: RunView['compile'];
  points: number | null;
  /** The average over all days. */
  result: number | null;
  ms: number | null;
  error: string;
  /** The finished days. After an error, some are missing. */
  days: Day[];
  output: string;
  /** Only for C++. */
  sanitizers?: DaySanitizers;
}

export interface ScoredResult extends Pick<ScoredRow, 'points' | 'result' | 'ms' | 'error'> {
  /** Compiler or syntax errors in the user's own code. */
  diagnostics: RunView['compile']['diagnostics'];
}

export type ChallengeRunState =
  | { step: 'running'; kind: SetName; steps: Partial<Record<StepName, ProgressEvent>> }
  | { step: 'done'; kind: 'practice'; result: PracticeResult }
  | { step: 'done'; kind: 'score' | 'final'; result: ScoredResult }
  | { step: 'error'; kind: SetName; message: string };

class ChallengeRun extends Live<ChallengeRunState> {
  readonly id = randomUUID();
}

function commonParts({ compile, days, points }: ChallengeResult, language: Language): Omit<ScoredResult, 'diagnostics'> {
  const buildError = language === 'python' ? 'The strategy has a syntax error' : 'The build failed';
  return { points, result: days?.average ?? null, ms: days?.ms ?? null, error: !compile.ok ? buildError : days!.error };
}

const viewDiagnostics = ({ compile }: ChallengeResult): RunView['compile']['diagnostics'] =>
  compile.diagnostics.map(({ kind, file, line, column, message, detail }) => ({ kind, file, line, column, message, detail }));

export interface ChallengeServices extends Environments {
  db: Db;
  loaded: LoadedChallenges;
  queue: JobQueue;
  limits?: Partial<Limits>;
}

const now = (): string => new Date().toISOString();
const ALREADY_FINAL = 'The final run of this challenge was already used.';
const SELECT_RUNS = 'SELECT id, kind, created_at AS date, points, result, ms, error FROM challenge_runs';

export class Challenges {
  /** The latest run of each challenge. */
  private runs = new Map<string, ChallengeRun>();
  private practicePoints = new Map<string, number>();

  constructor(private services: ChallengeServices) {}

  private get(id: string): Challenge {
    const challenge = this.services.loaded.challenges.get(id);
    if (!challenge) throw new RequestError(404, 'There is no challenge with this id.');
    return challenge;
  }

  list(): ChallengeList {
    const best = new Map((this.services.db.prepare('SELECT challenge_id || kind AS key, max(points) AS points FROM challenge_runs GROUP BY key').all() as
      { key: string; points: number | null }[]).map((r) => [r.key, r.points]));
    return {
      challenges: [...this.services.loaded.challenges.values()].map(({ id, language, title, summary, difficulty }) =>
        ({ id, language, title, summary, difficulty, bestScore: best.get(`${id}score`) ?? null, finalScore: best.get(`${id}final`) ?? null })),
      errors: this.services.loaded.skipped.map(({ folder, issues }) =>
        `The folder challenges/${folder} is not a valid challenge (${issues[0]!.path ? `${issues[0]!.path}: ` : ''}${issues[0]!.message})`),
    };
  }

  private code(challenge: Challenge): string {
    const row = this.services.db.prepare('SELECT content FROM challenge_code WHERE challenge_id = ?').get(challenge.id) as { content: string } | undefined;
    return row?.content ?? challenge.starter;
  }

  private shownHints(challenge: Challenge): number {
    const row = this.services.db.prepare('SELECT shown FROM challenge_hints WHERE challenge_id = ?').get(challenge.id) as { shown: number } | undefined;
    return Math.min(row?.shown ?? 0, challenge.hints.length);
  }

  view(id: string): ChallengeView {
    const c = this.get(id);
    return {
      id, language: c.language, title: c.title, difficulty: c.difficulty, description: c.description, timeLimitSeconds: c.timeLimitSeconds,
      files: [
        { path: STRATEGY_FILE[c.language], content: this.code(c), readOnly: false },
        ...Object.entries(c.market).map(([path, content]) => ({ path, content, readOnly: true })),
      ],
      starter: c.starter, hints: c.hints.slice(0, this.shownHints(c)), totalHints: c.hints.length,
      history: this.services.db.prepare(`${SELECT_RUNS} WHERE challenge_id = ? ORDER BY id DESC`).all(id) as ScoredRow[],
      practicePoints: this.practicePoints.get(id) ?? null,
      run: this.runs.get(id)?.id ?? null,
    };
  }

  saveCode(id: string, code: string): void {
    this.get(id);
    this.services.db.prepare(`INSERT INTO challenge_code (challenge_id, content, updated_at) VALUES (?, ?, ?)
      ON CONFLICT DO UPDATE SET content = excluded.content, updated_at = excluded.updated_at`).run(id, code, now());
  }

  /** Reveals hints up to `count`, but only one more than before. */
  showHint(id: string, count: number): string[] {
    const challenge = this.get(id);
    const shown = this.shownHints(challenge);
    if (count > Math.min(shown + 1, challenge.hints.length)) throw new RequestError(409, 'Hints are revealed one at a time.');
    if (count > shown)
      this.services.db.prepare('INSERT INTO challenge_hints (challenge_id, shown) VALUES (?, ?) ON CONFLICT DO UPDATE SET shown = excluded.shown').run(id, count);
    return challenge.hints.slice(0, Math.max(shown, count));
  }

  reference(id: string): string {
    return this.get(id).reference;
  }

  /** The code of an old score or final run. */
  oldCode(id: string, run: number): string {
    const row = this.services.db.prepare('SELECT code FROM challenge_runs WHERE id = ? AND challenge_id = ?').get(run, id) as { code: string } | undefined;
    if (!row) throw new RequestError(404, 'There is no such run of this challenge.');
    return row.code;
  }

  run(runId: string): ChallengeRun | undefined {
    return [...this.runs.values()].find((r) => r.id === runId);
  }

  /**
   * Saves the code and starts a run with exactly that code. There is no await
   * between the checks and the new run, so two requests cannot both pass them.
   */
  startRun(id: string, kind: SetName, code: string | undefined): ChallengeRun {
    const challenge = this.get(id);
    if (this.runs.get(id)?.state.step === 'running') throw new RequestError(409, 'This challenge is already running. Wait until it is finished.');
    if (kind === 'final' && this.services.db.prepare("SELECT 1 FROM challenge_runs WHERE challenge_id = ? AND kind = 'final' AND points IS NOT NULL").get(id))
      throw new RequestError(409, ALREADY_FINAL);
    if (code !== undefined) this.saveCode(id, code);
    const run = new ChallengeRun({ step: 'running', kind, steps: {} });
    this.runs.set(id, run);
    void this.execute(run, challenge, kind, this.code(challenge));
    return run;
  }

  private async execute(run: ChallengeRun, challenge: Challenge, kind: SetName, code: string): Promise<void> {
    const { queue, limits = {} } = this.services;
    try {
      const found = await findTools(challenge.language, this.services);
      if (!found.ok) throw new Error(found.message);
      let steps: Partial<Record<StepName, ProgressEvent>> = {};
      const result = await queue.add(() => runChallenge(challenge, code, kind, found.tools, (event) => {
        steps = { ...steps, [event.step]: event };
        run.set({ step: 'running', kind, steps });
      }, limits));
      const common = commonParts(result, challenge.language);
      const diagnostics = viewDiagnostics(result);
      if (kind === 'practice') {
        if (result.points !== null) this.practicePoints.set(challenge.id, result.points);
        const { ok, command, ms } = result.compile;
        run.set({
          step: 'done', kind,
          result: {
            ...common, compile: { ok, command, ms, diagnostics }, days: result.days?.days ?? [], output: result.days?.output ?? '',
            ...(result.sanitizers ? { sanitizers: result.sanitizers } : {}),
          },
        });
        return;
      }
      // Saved before anybody sees it, so that a second final result can never be shown.
      this.saveRun(challenge.id, kind, code, common);
      run.set({ step: 'done', kind, result: { ...common, diagnostics: diagnostics.filter((d) => d.kind === 'error') } });
    } catch (error) {
      run.set({ step: 'error', kind, message: error instanceof Error ? error.message : String(error) });
    }
  }

  private saveRun(id: string, kind: 'score' | 'final', code: string, { points, result, ms, error }: Omit<ScoredResult, 'diagnostics'>): void {
    try {
      this.services.db.prepare('INSERT INTO challenge_runs (challenge_id, kind, created_at, points, result, ms, error, code) VALUES (?, ?, ?, ?, ?, ?, ?, ?)')
        .run(id, kind, now(), points, result, ms, error, code);
    } catch (e) {
      // Another window of the app, on another port, was faster.
      if ((e as { code?: string }).code === 'SQLITE_CONSTRAINT_UNIQUE') throw new Error(ALREADY_FINAL);
      throw e;
    }
  }
}
