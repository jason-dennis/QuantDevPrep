import { randomUUID } from 'node:crypto';
import type { Db } from '../db.ts';
import type { Clock } from '../interviews/interviews.ts';
import { RequestError } from '../request-error.ts';
import { isRightNumber, isSameText } from './answers.ts';
import { chooseQuestions, dayOf, dueDay, KNOWN_BOX, nextBox, type Boxed } from './boxes.ts';
import type { Question, QuizSection } from './format.ts';

export interface QuizCounts { total: number; due: number; new: number; known: number }
export interface QuizList { sections: (QuizCounts & { id: string; title: string })[]; all: QuizCounts; errors: string[] }

/** A question without its answer. */
export interface AskedQuestion {
  /** From 1. */
  position: number;
  /** Grows when a wrong question is added to the end. */
  total: number;
  section: string;
  type: Question['type'];
  question: string;
  /** For "choice", in random order. */
  options: string[];
  /** It was wrong before, in the same session. */
  again: boolean;
}
export interface QuizFeedback {
  right: boolean;
  /** The right answer: an option, a number, a text, or null for an open question. */
  answer: string | null;
  points: string[];
  explanation: string;
}
export interface QuizSummary { questions: number; right: number; wrong: { question: string; answer: string | null; points: string[]; explanation: string }[] }
export interface QuizStart { id: string; next: AskedQuestion }
/** For an open question, the points come first, and the user ticks them. */
export type QuizReply =
  | { state: 'points'; points: string[] }
  | { state: 'answered'; feedback: QuizFeedback; next: AskedQuestion | null; summary: QuizSummary | null };

interface Item { question: Question; section: string; again: boolean; options: string[] }
interface Session { id: string; items: Item[]; position: number; showedPoints: boolean; right: number; wrong: Question[] }

const KEPT_SESSIONS = 20;
const NEEDED_POINTS = 2;

function shuffle<T>(list: T[]): T[] {
  const mixed = [...list];
  for (let i = mixed.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [mixed[i], mixed[j]] = [mixed[j]!, mixed[i]!];
  }
  return mixed;
}

const answerOf = (q: Question): string | null => (q.type === 'choice' ? q.options[q.answer]! : q.type === 'open' ? null : String(q.answer));
const solutionOf = (q: Question) => ({ answer: answerOf(q), points: q.type === 'open' ? q.points : [], explanation: q.explanation });

export class Quiz {
  /** Only in memory. The boxes are saved after each answer, so nothing is lost with a session. */
  private sessions = new Map<string, Session>();

  constructor(private db: Db, private sections: QuizSection[], private clock: Clock) {}

  private boxes(): Map<string, Boxed> {
    return new Map((this.db.prepare('SELECT question_id AS id, box, due_day AS dueDay, answered_at AS answeredAt FROM quiz_boxes').all() as
      (Boxed & { id: string })[]).map((r) => [r.id, r]));
  }

  list(): Omit<QuizList, 'errors'> {
    const boxes = this.boxes();
    const today = dayOf(this.clock());
    const count = (questions: Question[]): QuizCounts => {
      const own = questions.map((q) => boxes.get(q.id));
      return {
        total: own.length, due: own.filter((b) => b && b.dueDay <= today).length,
        new: own.filter((b) => !b).length, known: own.filter((b) => b && b.box >= KNOWN_BOX).length,
      };
    };
    return { sections: this.sections.map((s) => ({ id: s.id, title: s.title, ...count(s.questions) })), all: count(this.sections.flatMap((s) => s.questions)) };
  }

  /** Without a section, the questions come from all of them. */
  start(section: string | null): QuizStart {
    const chosen = section === null ? this.sections : this.sections.filter((s) => s.id === section);
    if (section !== null && chosen.length === 0) throw new RequestError(404, 'There is no quiz section with this id.');
    // New questions of all sections are mixed, or the first section would come first for weeks.
    const all = chosen.flatMap((s) => s.questions);
    const picked = chooseQuestions(section === null ? shuffle(all) : all, this.boxes(), dayOf(this.clock()));
    if (picked.length === 0) throw new RequestError(409, 'Nothing is due, and there are no new questions. Come back tomorrow.');
    const titles = new Map(chosen.flatMap((s) => s.questions.map((q) => [q.id, s.title] as const)));
    const session: Session = {
      id: randomUUID(), position: 0, showedPoints: false, right: 0, wrong: [],
      items: picked.map((question) => this.item(question, titles.get(question.id)!, false)),
    };
    this.sessions.set(session.id, session);
    for (const old of this.sessions.keys()) if (this.sessions.size > KEPT_SESSIONS) this.sessions.delete(old);
    return { id: session.id, next: this.ask(session)! };
  }

  private item = (question: Question, section: string, again: boolean): Item =>
    ({ question, section, again, options: question.type === 'choice' ? shuffle(question.options) : [] });

  private ask({ items, position }: Session): AskedQuestion | null {
    const item = items[position];
    if (!item) return null;
    const { question: { type, question }, section, again, options } = item;
    return { position: position + 1, total: items.length, section, type, question, options, again };
  }

  private current(id: string, position: number): { session: Session; item: Item } {
    const session = this.sessions.get(id);
    if (!session) throw new RequestError(404, 'This session is no longer available, because QuantDevPrep was restarted. Your answers are saved.');
    const item = session.items[position - 1];
    if (!item || session.position !== position - 1) throw new RequestError(409, 'This question was already answered.');
    return { session, item };
  }

  /** `answer` is the position of an option, or a text. */
  answer(id: string, position: number, answer: string | number): QuizReply {
    const { session, item: { question: q, options } } = this.current(id, position);
    if (q.type === 'choice') {
      const option = typeof answer === 'number' ? options[answer] : undefined;
      if (option === undefined) throw new RequestError(400, 'Choose one of the options.');
      return this.finish(session, option === q.options[q.answer]);
    }
    if (typeof answer !== 'string' || !answer.trim()) throw new RequestError(400, 'Type an answer first.');
    if (q.type === 'open') {
      session.showedPoints = true;
      return { state: 'points', points: q.points };
    }
    if (q.type === 'text') return this.finish(session, isSameText(answer, q.answer));
    const right = isRightNumber(answer, q.answer, q.tolerance, { percentIsUnit: true });
    if (right === null) throw new RequestError(400, 'This is not a number. Type for example 12, 0.5 or 3/8.');
    return this.finish(session, right);
  }

  /** The points of an open question that the user had. */
  tick(id: string, position: number, ticks: boolean[]): QuizReply {
    const { session, item: { question } } = this.current(id, position);
    if (question.type !== 'open' || !session.showedPoints) throw new RequestError(409, 'Write an answer first.');
    if (ticks.length !== question.points.length) throw new RequestError(400, `There are ${question.points.length} points.`);
    return this.finish(session, ticks.filter(Boolean).length >= NEEDED_POINTS);
  }

  private finish(session: Session, right: boolean): QuizReply {
    const { question, section, again } = session.items[session.position]!;
    // The second answer in one session changes nothing.
    if (!again) {
      const now = this.clock();
      const box = nextBox(this.boxes().get(question.id)?.box ?? null, right);
      this.db.prepare(`INSERT INTO quiz_boxes (question_id, box, due_day, answered_at) VALUES (?, ?, ?, ?)
        ON CONFLICT DO UPDATE SET box = excluded.box, due_day = excluded.due_day, answered_at = excluded.answered_at`)
        .run(question.id, box, dueDay(box, dayOf(now)), new Date(now).toISOString());
      if (right) session.right++;
      else {
        session.wrong.push(question);
        session.items.push(this.item(question, section, true));
      }
    }
    session.position++;
    session.showedPoints = false;
    const next = this.ask(session);
    const summary = next ? null : {
      questions: session.right + session.wrong.length, right: session.right,
      wrong: session.wrong.map((q) => ({ question: q.question, ...solutionOf(q) })),
    };
    return { state: 'answered', feedback: { right, ...solutionOf(question) }, next, summary };
  }
}
