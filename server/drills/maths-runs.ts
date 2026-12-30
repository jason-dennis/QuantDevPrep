import { randomUUID } from 'node:crypto';
import type { Db } from '../db.ts';
import type { Clock } from '../interviews/interviews.ts';
import { RequestError } from '../request-error.ts';
import { isRightNumber, parseAnswer } from './answers.ts';
import { createQuestion, type Level, type MathsQuestion } from './maths.ts';

export interface MathsMistake { question: string; typed: string; answer: string }
export interface MathsResult {
  points: number; right: number; wrong: number; skipped: number;
  /** null if there was no answer at all. */
  secondsPerQuestion: number | null;
  mistakes: MathsMistake[];
}
export interface MathsRun { date: string; points: number }
export type MathsReply =
  | { state: 'running'; id: string; number: number; question: string; remainingMs: number }
  | { state: 'done'; result: MathsResult };

interface Run { id: string; level: Level; minutes: number; endsAt: number; number: number; question: MathsQuestion; right: number; skipped: number; mistakes: MathsMistake[] }

const KEPT_RUNS = 20;

export class MathsRuns {
  /** Only in memory until they are complete. A run that was left is not saved. */
  private runs = new Map<string, Run>();

  constructor(private db: Db, private clock: Clock) {}

  start(level: Level, minutes: number): MathsReply {
    const run: Run = {
      id: randomUUID(), level, minutes, endsAt: this.clock() + minutes * 60_000, number: 1, question: createQuestion(level, null), right: 0, skipped: 0, mistakes: [],
    };
    this.runs.set(run.id, run);
    for (const old of this.runs.keys()) if (this.runs.size > KEPT_RUNS) this.runs.delete(old);
    return this.reply(run);
  }

  private reply(run: Run): MathsReply {
    const remainingMs = run.endsAt - this.clock();
    if (remainingMs > 0) return { state: 'running', id: run.id, number: run.number, question: run.question.text, remainingMs };
    this.runs.delete(run.id);
    const { right, skipped, mistakes } = run;
    const wrong = mistakes.length, all = right + wrong + skipped;
    this.db.prepare('INSERT INTO maths_runs (created_at, level, minutes, correct, wrong, skipped, mistakes) VALUES (?, ?, ?, ?, ?, ?, ?)')
      .run(new Date(run.endsAt).toISOString(), run.level, run.minutes, right, wrong, skipped, JSON.stringify(mistakes));
    return { state: 'done', result: { points: right - wrong, right, wrong, skipped, secondsPerQuestion: all > 0 ? (run.minutes * 60) / all : null, mistakes } };
  }

  private find(id: string): Run {
    const run = this.runs.get(id);
    if (!run) throw new RequestError(404, 'This run is no longer available. Start a new one.');
    return run;
  }

  /** An empty text skips the question. An answer after the end does not count. */
  answer(id: string, number: number, text: string): MathsReply {
    const run = this.find(id);
    if (this.clock() >= run.endsAt) return this.reply(run);
    if (number !== run.number) throw new RequestError(409, 'This question was already answered.');
    const { answer, text: question } = run.question;
    if (!text.trim()) run.skipped++;
    else {
      const right = isRightNumber(text, parseAnswer(answer)!);
      if (right === null) throw new RequestError(400, 'This is not a number.');
      if (right) run.right++;
      else run.mistakes.push({ question, typed: text.trim(), answer });
    }
    run.number++;
    run.question = createQuestion(run.level, question);
    return this.reply(run);
  }

  /** The page asks when its clock is at 0. */
  state(id: string): MathsReply {
    return this.reply(this.find(id));
  }

  /** The last runs with the same level and time, the oldest first. */
  history(level: Level, minutes: number, count = 30): MathsRun[] {
    return (this.db.prepare('SELECT created_at AS date, correct - wrong AS points FROM maths_runs WHERE level = ? AND minutes = ? ORDER BY id DESC LIMIT ?')
      .all(level, minutes, count) as MathsRun[]).reverse();
  }
}
