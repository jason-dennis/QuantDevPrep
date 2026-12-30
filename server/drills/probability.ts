import type { Db } from '../db.ts';
import type { Clock } from '../interviews/interviews.ts';
import { RequestError } from '../request-error.ts';
import { isRightNumber, parseAnswer } from './answers.ts';
import type { ProbabilityProblem } from './format.ts';

/** The first result stays. Practising a problem again does not change it. */
export type ProbabilityState = 'new' | 'solved' | 'solved_with_hint' | 'shown';
export interface ProbabilityRow { id: string; title: string; topic: string; difficulty: ProbabilityProblem['difficulty']; state: ProbabilityState }
export interface ProbabilityList { problems: ProbabilityRow[]; errors: string[] }
export interface ProbabilityView {
  id: string; title: string; difficulty: ProbabilityProblem['difficulty']; question: string; state: ProbabilityState;
  /** null in the mode "Mixed", because it says how to solve the problem. */
  topic: string | null;
  /** Only if it was shown before. */
  hint: string | null;
}
export interface ProbabilitySolution { answer: string; explanation: string; topic: string }
export interface ProbabilityReply { right: boolean; solution: ProbabilitySolution | null }

interface Row { hintShown: number; result: Exclude<ProbabilityState, 'new'> | null }

export class Probability {
  constructor(private db: Db, private problems: ProbabilityProblem[], private clock: Clock) {}

  private find(id: string): ProbabilityProblem {
    const problem = this.problems.find((p) => p.id === id);
    if (!problem) throw new RequestError(404, 'There is no probability problem with this id.');
    return problem;
  }

  private row(id: string): Row {
    return (this.db.prepare('SELECT hint_shown AS hintShown, result FROM probability WHERE problem_id = ?').get(id) as Row | undefined) ?? { hintShown: 0, result: null };
  }

  private save(id: string, { hintShown, result }: Row): void {
    this.db.prepare(`INSERT INTO probability (problem_id, hint_shown, result, updated_at) VALUES (?, ?, ?, ?)
      ON CONFLICT DO UPDATE SET hint_shown = excluded.hint_shown, result = excluded.result, updated_at = excluded.updated_at`)
      .run(id, hintShown, result, new Date(this.clock()).toISOString());
  }

  private solution = ({ answer, explanation, topic }: ProbabilityProblem): ProbabilitySolution => ({ answer, explanation, topic });

  list(): ProbabilityRow[] {
    return this.problems.map(({ id, title, topic, difficulty }) => ({ id, title, topic, difficulty, state: this.row(id).result ?? 'new' }));
  }

  view(id: string, mixed = false): ProbabilityView {
    const p = this.find(id);
    const { hintShown, result } = this.row(id);
    return { id, title: p.title, difficulty: p.difficulty, question: p.question, state: result ?? 'new', topic: mixed ? null : p.topic, hint: hintShown ? p.hint : null };
  }

  /** A random problem that is still new, and not `except` if there is another one. */
  mixed(except?: string): ProbabilityView | null {
    const open = this.problems.filter((p) => this.row(p.id).result === null);
    const others = open.filter((p) => p.id !== except);
    const from = others.length > 0 ? others : open;
    return from.length > 0 ? this.view(from[Math.floor(Math.random() * from.length)]!.id, true) : null;
  }

  answer(id: string, text: string): ProbabilityReply {
    const p = this.find(id);
    const right = isRightNumber(text, parseAnswer(p.answer)!, p.tolerance);
    if (right === null) throw new RequestError(400, 'This is not a number. Type for example 12, 0.375, 37.5% or 3/8.');
    if (!right) return { right, solution: null };
    const row = this.row(id);
    if (row.result === null) this.save(id, { ...row, result: row.hintShown ? 'solved_with_hint' : 'solved' });
    return { right, solution: this.solution(p) };
  }

  hint(id: string): string {
    const p = this.find(id);
    this.save(id, { ...this.row(id), hintShown: 1 });
    return p.hint;
  }

  show(id: string): ProbabilitySolution {
    const p = this.find(id);
    const row = this.row(id);
    if (row.result === null) this.save(id, { ...row, result: 'shown' });
    return this.solution(p);
  }
}
