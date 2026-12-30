import type { Db } from '../db.ts';
import type { Language } from '../runner/types.ts';
import { RequestError } from '../request-error.ts';
import type { LoadedInterviews, PlannedInterview } from './load.ts';

export type Clock = () => number;

/** What the user may know before the start. */
export interface InterviewCard {
  number: number;
  language: Language;
  minutes: number;
  stages: number;
  state: 'new' | 'running' | 'done';
  /** Only for one that is done. */
  done: { date: string; stagesPassed: number; title: string } | null;
}
export interface InterviewList { interviews: InterviewCard[]; errors: string[] }

export interface RunningInterview { number: number; remainingMs: number }

export interface InterviewResult {
  number: number;
  problemId: string;
  title: string;
  language: Language;
  date: string;
  minutes: number;
  /** From the start to the end. */
  usedMs: number;
  end: 'solved' | 'time' | 'gave_up';
  stagesPassed: number;
  /** The title and the time are null for a stage that was never reached. */
  stages: { title: string | null; passed: boolean; ms: number | null; submissions: number }[];
  /** A submission from before the end is still being tested. */
  checking: boolean;
  reflection: string;
}
export type InterviewView =
  | { state: 'new'; card: InterviewCard }
  | { state: 'running'; number: number; problemId: string; remainingMs: number }
  | { state: 'done'; result: InterviewResult };

/** For the dashboard. */
export interface LastInterview { number: number; date: string; stagesPassed: number; stages: number }

interface Row {
  problemId: string; number: number; language: Language; minutes: number; stages: number;
  startedAt: string; endsAt: string; gaveUpAt: string | null; reflection: string;
}
interface Sent { id: number; stage: number; sentAt: string; passed: number | null }
export interface PendingSubmission { id: number; problemId: string; stage: number; files: Record<string, string> }

const SELECT = `SELECT problem_id AS problemId, number, language, minutes, stages, started_at AS startedAt, ends_at AS endsAt,
  gave_up_at AS gaveUpAt, reflection FROM interviews`;

/**
 * The rules of docs/interviews.md. Only the start, the giving up and the
 * submissions are stored. Everything else follows from them and the clock, so
 * closing the page or restarting the app changes nothing.
 */
export class Interviews {
  private plan: PlannedInterview[];

  constructor(private db: Db, private loaded: LoadedInterviews = { interviews: [], errors: [], invalid: [] }, private clock: Clock = Date.now) {
    this.plan = loaded.interviews;
  }

  private byId = (id: string): PlannedInterview | undefined => this.plan.find((i) => i.problem.manifest.id === id);

  private planned(number: number): PlannedInterview {
    const found = this.plan.find((i) => i.number === number);
    if (!found) throw new RequestError(404, 'There is no interview with this number.');
    return found;
  }

  problemId(number: number): string { return this.planned(number).problem.manifest.id; }
  language(number: number): Language { return this.planned(number).problem.manifest.language; }

  private row(problemId: string): Row | undefined {
    return this.db.prepare(`${SELECT} WHERE problem_id = ?`).get(problemId) as Row | undefined;
  }

  private sent(problemId: string): Sent[] {
    return this.db.prepare('SELECT id, stage, sent_at AS sentAt, passed FROM interview_submissions WHERE problem_id = ? ORDER BY id').all(problemId) as Sent[];
  }

  private status(row: Row, at = this.clock()) {
    const sent = this.sent(row.problemId);
    // When each stage was passed. The time of sending counts, not the time of the tests.
    const passes: string[] = [];
    for (const s of sent) if (s.passed && s.stage === passes.length + 1) passes.push(s.sentAt);
    const solved = passes.length === row.stages;
    const running = !solved && row.gaveUpAt === null && at < Date.parse(row.endsAt);
    const end: InterviewResult['end'] = solved ? 'solved' : row.gaveUpAt !== null ? 'gave_up' : 'time';
    return { sent, passes, running, end, endedAt: solved ? passes.at(-1)! : row.gaveUpAt ?? row.endsAt };
  }

  /** The problem of the interview that is running now. */
  runningId(): string | null {
    const now = new Date(this.clock()).toISOString();
    const rows = this.db.prepare(`${SELECT} WHERE gave_up_at IS NULL AND ends_at > ?`).all(now) as Row[];
    return rows.find((row) => this.status(row).running)?.problemId ?? null;
  }

  isRunning(problemId: string): boolean {
    const row = this.row(problemId);
    return row !== undefined && this.status(row).running;
  }

  /** Whether a problem can be used, and whether it is in the lists. A problem that is no interview is always open. */
  access(problemId: string): 'closed' | 'running' | 'open' {
    if (!this.byId(problemId)) return 'open';
    const row = this.row(problemId);
    return !row ? 'closed' : this.status(row).running ? 'running' : 'open';
  }

  isInterview(problemId: string): boolean {
    return this.byId(problemId) !== undefined;
  }

  running(): RunningInterview | null {
    const id = this.runningId();
    if (id === null) return null;
    const row = this.row(id)!;
    return { number: row.number, remainingMs: Date.parse(row.endsAt) - this.clock() };
  }

  /** Set while this problem is the running interview. */
  runningFor(problemId: string): RunningInterview | null {
    return this.isRunning(problemId) ? this.running() : null;
  }

  private card({ number, minutes, problem: { manifest } }: PlannedInterview): InterviewCard {
    const row = this.row(manifest.id);
    const card = { number, language: manifest.language, minutes, stages: manifest.stages.length };
    if (!row) return { ...card, state: 'new', done: null };
    const { running, passes } = this.status(row);
    if (running) return { ...card, state: 'running', done: null };
    return { ...card, state: 'done', done: { date: row.startedAt, stagesPassed: passes.length, title: manifest.title } };
  }

  list(): InterviewList {
    return { interviews: this.plan.map((i) => this.card(i)), errors: this.loaded.errors };
  }

  view(number: number): InterviewView {
    const planned = this.planned(number);
    const { id, title, stages } = planned.problem.manifest;
    const row = this.row(id);
    if (!row) return { state: 'new', card: this.card(planned) };
    const { sent, passes, running, end, endedAt } = this.status(row);
    if (running) return { state: 'running', number, problemId: id, remainingMs: Date.parse(row.endsAt) - this.clock() };
    const times = [row.startedAt, ...passes].map((t) => Date.parse(t));
    return {
      state: 'done',
      result: {
        number, problemId: id, title, language: row.language, date: row.startedAt, minutes: row.minutes,
        usedMs: Date.parse(endedAt) - Date.parse(row.startedAt), end, stagesPassed: passes.length,
        stages: Array.from({ length: row.stages }, (_, i) => ({
          // Later stages are still locked, also in the problem.
          title: i <= passes.length ? stages[i]?.title ?? null : null,
          passed: i < passes.length,
          ms: i < passes.length ? times[i + 1]! - times[i]! : i === passes.length ? Date.parse(endedAt) - times[i]! : null,
          submissions: sent.filter((s) => s.stage === i + 1 && s.passed !== null).length,
        })),
        checking: sent.some((s) => s.passed === null), reflection: row.reflection,
      },
    };
  }

  last(language: Language, count: number): LastInterview[] {
    return (this.db.prepare(`${SELECT} WHERE language = ? ORDER BY started_at DESC`).all(language) as Row[])
      .map((row) => ({ row, status: this.status(row) })).filter(({ status }) => !status.running).slice(0, count)
      .map(({ row, status }) => ({ number: row.number, date: row.startedAt, stagesPassed: status.passes.length, stages: row.stages }));
  }

  /** The time begins now. */
  start(number: number): void {
    const { minutes, problem: { manifest: { id, language, stages } } } = this.planned(number);
    this.db.transaction(() => {
      const running = this.running();
      if (running) throw new RequestError(409, `Interview ${running.number} is still running. Only one can run at a time.`);
      if (this.row(id)) throw new RequestError(409, 'You have already done this interview. Each one can be done only once.');
      const now = this.clock();
      this.db.prepare('INSERT INTO interviews (problem_id, number, language, minutes, stages, started_at, ends_at) VALUES (?, ?, ?, ?, ?, ?, ?)')
        .run(id, number, language, minutes, stages.length, new Date(now).toISOString(), new Date(now + minutes * 60_000).toISOString());
    }).immediate();
  }

  giveUp(number: number): void {
    const id = this.problemId(number);
    if (!this.isRunning(id)) throw new RequestError(409, 'This interview is not running.');
    this.db.prepare('UPDATE interviews SET gave_up_at = ? WHERE problem_id = ?').run(new Date(this.clock()).toISOString(), id);
  }

  reflect(number: number, text: string): void {
    const id = this.problemId(number);
    if (this.access(id) !== 'open') throw new RequestError(409, 'You can write this after the interview.');
    this.db.prepare('UPDATE interviews SET reflection = ? WHERE problem_id = ?').run(text, id);
  }

  time(): number { return this.clock(); }

  /** Notes a submission if the interview was running at that time. Its result comes later, maybe after the end. */
  submitted(problemId: string, stage: number, files: Record<string, string>, at: number): number | null {
    const row = this.row(problemId);
    if (!row || !this.status(row, at).running) return null;
    return Number(this.db.prepare('INSERT INTO interview_submissions (problem_id, stage, sent_at, files) VALUES (?, ?, ?, ?)')
      .run(problemId, stage, new Date(at).toISOString(), JSON.stringify(files)).lastInsertRowid);
  }

  tested(submission: number, passed: boolean): void {
    this.db.prepare('UPDATE interview_submissions SET passed = ? WHERE id = ?').run(passed ? 1 : 0, submission);
  }

  /** The tests could not run, for example without a compiler. */
  forget(submission: number): void {
    // While the app stops, it stays, and is tested after the next start.
    if (!this.db.open) return;
    this.db.prepare('DELETE FROM interview_submissions WHERE id = ? AND passed IS NULL').run(submission);
  }

  /** Submissions without a result, because the app was stopped. */
  untested(): PendingSubmission[] {
    return (this.db.prepare('SELECT id, problem_id AS problemId, stage, files FROM interview_submissions WHERE passed IS NULL ORDER BY id').all() as
      (Omit<PendingSubmission, 'files'> & { files: string })[]).map((s) => ({ ...s, files: JSON.parse(s.files) as Record<string, string> }));
  }
}
