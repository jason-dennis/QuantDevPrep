import type { FastifyInstance } from 'fastify';
import type { ProblemStore } from '../problems/store.ts';
import { RequestError } from '../request-error.ts';
import { findRunner, type Environments } from '../runner/languages.ts';
import type { Language } from '../runner/types.ts';
import { object } from '../workspace/routes.ts';
import type { Interviews } from './interviews.ts';

const params = { type: 'object', properties: { number: { type: 'integer', minimum: 1, maximum: 9999 } } };

export function interviewRoutes(app: FastifyInstance, interviews: Interviews, store: ProblemStore, tools: Environments): void {
  type Number = { Params: { number: number } };
  app.get('/api/interviews', () => interviews.list());
  app.get('/api/interviews/running', () => ({ running: interviews.running() }));
  app.get<{ Querystring: { language: Language } }>('/api/interviews/last', {
    schema: { querystring: object({ language: { enum: ['cpp', 'python'] } }) },
  }, ({ query }) => ({ interviews: interviews.last(query.language, 4) }));
  app.get<Number>('/api/interviews/:number', { schema: { params } }, ({ params: p }) => interviews.view(p.number));

  app.post<Number>('/api/interviews/:number/start', { schema: { params } }, async ({ params: p }) => {
    // The time must not begin if the code cannot run.
    const found = await findRunner(interviews.language(p.number), tools);
    if (!found.ok) throw new RequestError(409, found.message);
    if (store.isOwn(interviews.problemId(p.number)))
      throw new RequestError(409, 'This interview cannot start, because one of your own problems has the same id.');
    interviews.start(p.number);
    return { ok: true };
  });

  app.post<Number>('/api/interviews/:number/give-up', { schema: { params } }, ({ params: p }) => {
    interviews.giveUp(p.number);
    return { ok: true };
  });

  app.put<Number & { Body: { text: string } }>('/api/interviews/:number/reflection', {
    schema: { params, body: object({ text: { type: 'string', maxLength: 50_000 } }) },
  }, ({ params: p, body }) => {
    interviews.reflect(p.number, body.text);
    return { ok: true };
  });
}
