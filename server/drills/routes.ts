import type { FastifyInstance } from 'fastify';
import type { Db } from '../db.ts';
import type { Clock } from '../interviews/interviews.ts';
import { object, params } from '../workspace/routes.ts';
import type { LoadedDrills } from './load.ts';
import { DURATIONS, LEVELS, type Level } from './maths.ts';
import { MathsRuns } from './maths-runs.ts';
import { Probability, type ProbabilityList } from './probability.ts';
import { Quiz, type QuizList } from './quiz.ts';
import { Structures, type StructureList, type StructureStep } from './structures.ts';

const text = { type: 'string', maxLength: 20_000 };
const short = { type: 'string', maxLength: 1000 };
const position = { type: 'integer', minimum: 1 };
const ticks = { type: 'array', maxItems: 10, items: { type: 'boolean' } };

export function drillRoutes(app: FastifyInstance, db: Db, drills: LoadedDrills, clock: Clock): void {
  type Id = { Params: { id: string } };
  const schema = (properties: Record<string, object>) => ({ schema: { params, body: object(properties) } });
  const errors = (part: LoadedDrills['broken'][number]['part']): string[] =>
    drills.broken.filter((b) => b.part === part).map((b) => `drills/${b.file} is not valid, so it is not used. To see why, run: npm run check-drills`);

  const quiz = new Quiz(db, drills.sections, clock);
  app.get('/api/drills/quiz', (): QuizList => ({ ...quiz.list(), errors: errors('quiz') }));
  app.post<{ Body: { section?: string } }>('/api/drills/quiz/sessions', {
    schema: { body: { type: 'object', additionalProperties: false, properties: { section: { type: 'string' } } } },
  }, ({ body }) => quiz.start(body.section ?? null));
  // A text stays a text and a number a number: "3" is a typed answer, and 3 is an option.
  app.post<Id & { Body: { position: number; answer?: string; option?: number } }>('/api/drills/quiz/sessions/:id/answer', {
    schema: { params, body: { type: 'object', required: ['position'], additionalProperties: false, properties: { position, answer: text, option: { type: 'integer', minimum: 0, maximum: 3 } } } },
  }, ({ params: p, body }) => quiz.answer(p.id, body.position, body.option ?? body.answer ?? ''));
  app.post<Id & { Body: { position: number; ticks: boolean[] } }>('/api/drills/quiz/sessions/:id/ticks', schema({ position, ticks }),
    ({ params: p, body }) => quiz.tick(p.id, body.position, body.ticks));

  const structures = new Structures(db, drills.scenarios, clock);
  app.get('/api/drills/structures', (): StructureList => ({ scenarios: structures.list(), errors: errors('structures') }));
  app.get<Id>('/api/drills/structures/:id', { schema: { params } }, ({ params: p }) => structures.view(p.id));
  app.post<Id & { Body: { answer: string } }>('/api/drills/structures/:id/tries', schema({ answer: text }), ({ params: p, body }) => structures.begin(p.id, body.answer));
  app.post<{ Params: { id: number }; Body: { answer?: string; ticks?: boolean[] } }>('/api/drills/structure-tries/:id', {
    schema: {
      params: { type: 'object', properties: { id: position } },
      body: { type: 'object', additionalProperties: false, minProperties: 1, maxProperties: 1, properties: { answer: text, ticks } },
    },
  }, ({ params: p, body }) => structures.next(p.id, body as StructureStep));

  const probability = new Probability(db, drills.problems, clock);
  app.get('/api/drills/probability', (): ProbabilityList => ({ problems: probability.list(), errors: errors('probability') }));
  app.get<{ Querystring: { except?: string } }>('/api/drills/probability-mixed', ({ query }) => ({ problem: probability.mixed(query.except) }));
  app.get<Id>('/api/drills/probability/:id', { schema: { params } }, ({ params: p }) => probability.view(p.id));
  app.post<Id & { Body: { answer: string } }>('/api/drills/probability/:id/answer', schema({ answer: short }), ({ params: p, body }) => probability.answer(p.id, body.answer));
  app.post<Id>('/api/drills/probability/:id/hint', { schema: { params } }, ({ params: p }) => ({ hint: probability.hint(p.id) }));
  app.post<Id>('/api/drills/probability/:id/show', { schema: { params } }, ({ params: p }) => probability.show(p.id));

  const maths = new MathsRuns(db, clock);
  const settings = { level: { type: 'integer', enum: LEVELS }, minutes: { type: 'integer', enum: DURATIONS } };
  type Settings = { level: Level; minutes: number };
  app.get<{ Querystring: Settings }>('/api/drills/maths/history', { schema: { querystring: object(settings) } }, ({ query }) => ({ runs: maths.history(query.level, query.minutes) }));
  app.post<{ Body: Settings }>('/api/drills/maths', { schema: { body: object(settings) } }, ({ body }) => maths.start(body.level, body.minutes));
  app.get<Id>('/api/drills/maths/:id', { schema: { params } }, ({ params: p }) => maths.state(p.id));
  app.post<Id & { Body: { number: number; answer: string } }>('/api/drills/maths/:id/answer', schema({ number: position, answer: short }),
    ({ params: p, body }) => maths.answer(p.id, body.number, body.answer));
}
