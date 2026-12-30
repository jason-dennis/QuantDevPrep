import type { Db } from '../db.ts';
import type { Clock } from '../interviews/interviews.ts';
import { RequestError } from '../request-error.ts';
import type { Scenario } from './format.ts';

export interface StructureRow { id: string; title: string; difficulty: Scenario['difficulty']; tries: number; best: { ticks: number; points: number } | null }
export interface StructureList { scenarios: StructureRow[]; errors: string[] }

/** One of the two steps after its answer was written. */
interface Answered { answer: string; solution: string; points: string[]; ticks: boolean[] | null }
export interface StructureTry {
  id: number;
  date: string;
  first: Answered & { trap: string };
  /** The new requirement, after the first ticks. */
  change: { story: string; answered: Answered | null } | null;
  /** The number of ticks, when everything is done. */
  result: { ticks: number; points: number } | null;
}
export interface StructureView {
  id: string; title: string; difficulty: Scenario['difficulty']; story: string; operations: string[];
  /** The try that is not finished yet. */
  current: StructureTry | null;
  /** The finished ones, newest first. */
  earlier: StructureTry[];
}
export type StructureStep = { answer: string } | { ticks: boolean[] };

interface Row { id: number; scenarioId: string; date: string; answer: string; ticks: string | null; changeAnswer: string | null; changeTicks: string | null }
const SELECT = `SELECT id, scenario_id AS scenarioId, created_at AS date, answer, ticks, change_answer AS changeAnswer, change_ticks AS changeTicks FROM structure_tries`;
const toTicks = (text: string | null): boolean[] | null => (text === null ? null : JSON.parse(text) as boolean[]);

export class Structures {
  constructor(private db: Db, private scenarios: Scenario[], private clock: Clock) {}

  private find(id: string): Scenario {
    const scenario = this.scenarios.find((s) => s.id === id);
    if (!scenario) throw new RequestError(404, 'There is no scenario with this id.');
    return scenario;
  }

  private rows(id: string): Row[] {
    return this.db.prepare(`${SELECT} WHERE scenario_id = ? ORDER BY id DESC`).all(id) as Row[];
  }

  /** Every step contains only what follows from the answers so far. */
  private toTry(s: Scenario, row: Row): StructureTry {
    const ticks = toTicks(row.ticks), changeTicks = toTicks(row.changeTicks);
    const both = ticks && changeTicks && [...ticks, ...changeTicks];
    return {
      id: row.id, date: row.date,
      first: { answer: row.answer, solution: s.answer, points: s.points, ticks, trap: s.trap },
      change: ticks && {
        story: s.change.story,
        answered: row.changeAnswer === null ? null : { answer: row.changeAnswer, solution: s.change.answer, points: s.change.points, ticks: changeTicks },
      },
      result: both && { ticks: both.filter(Boolean).length, points: both.length },
    };
  }

  list(): StructureRow[] {
    return this.scenarios.map((s) => {
      const results = this.rows(s.id).map((row) => this.toTry(s, row).result).filter((r) => r !== null);
      const best = results.reduce<StructureRow['best']>((max, r) => (max && max.ticks / max.points >= r.ticks / r.points ? max : r), null);
      return { id: s.id, title: s.title, difficulty: s.difficulty, tries: results.length, best };
    });
  }

  view(id: string): StructureView {
    const s = this.find(id);
    const tries = this.rows(id).map((row) => this.toTry(s, row));
    return {
      id, title: s.title, difficulty: s.difficulty, story: s.story, operations: s.operations,
      current: tries.find((t) => !t.result) ?? null, earlier: tries.filter((t) => t.result),
    };
  }

  /** The first answer begins a new try. */
  begin(id: string, answer: string): StructureTry {
    const s = this.find(id);
    if (!answer.trim()) throw new RequestError(400, 'Write an answer first.');
    if (this.view(id).current) throw new RequestError(409, 'You have an unfinished try for this scenario. Reload the page.');
    const { lastInsertRowid } = this.db.prepare('INSERT INTO structure_tries (scenario_id, created_at, answer) VALUES (?, ?, ?)')
      .run(id, new Date(this.clock()).toISOString(), answer);
    return this.toTry(s, this.db.prepare(`${SELECT} WHERE id = ?`).get(lastInsertRowid) as Row);
  }

  /** The ticks, then the answer for the change, then its ticks. */
  next(tryId: number, step: StructureStep): StructureTry {
    const get = (): Row | undefined => this.db.prepare(`${SELECT} WHERE id = ?`).get(tryId) as Row | undefined;
    const row = get();
    if (!row) throw new RequestError(404, 'There is no try with this number.');
    const s = this.find(row.scenarioId);
    const column = row.ticks === null ? 'ticks' : row.changeAnswer === null ? 'change_answer' : row.changeTicks === null ? 'change_ticks' : null;
    if (column === null || ('answer' in step) !== (column === 'change_answer')) throw new RequestError(409, 'This step was already done. Reload the page.');
    if ('answer' in step) {
      if (!step.answer.trim()) throw new RequestError(400, 'Write an answer first.');
    } else {
      const { length } = column === 'ticks' ? s.points : s.change.points;
      if (step.ticks.length !== length) throw new RequestError(400, `There are ${length} points.`);
    }
    this.db.prepare(`UPDATE structure_tries SET ${column} = ? WHERE id = ?`).run('answer' in step ? step.answer : JSON.stringify(step.ticks), tryId);
    return this.toTry(s, get()!);
  }
}
