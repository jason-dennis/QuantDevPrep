import type { FastifyInstance } from 'fastify';
import { object, params, type Stream } from '../workspace/routes.ts';
import type { Challenges } from './challenges.ts';
import { SET_NAMES, type SetName } from './format.ts';

const code = { type: 'string', maxLength: 1024 * 1024 };
const number = { type: 'integer', minimum: 1 };

export function challengeRoutes(app: FastifyInstance, challenges: Challenges, stream: Stream): void {
  type Id = { Params: { id: string } };
  app.get('/api/challenges', () => challenges.list());
  app.get<Id>('/api/challenges/:id', { schema: { params } }, async ({ params: p }) => challenges.view(p.id));

  app.put<Id & { Body: { code: string } }>('/api/challenges/:id/code', { schema: { params, body: object({ code }) } }, async ({ params: p, body }) => {
    challenges.saveCode(p.id, body.code);
    return { ok: true };
  });

  app.post<Id & { Body: { count: number } }>('/api/challenges/:id/hints', { schema: { params, body: object({ count: number }) } },
    async ({ params: p, body }) => ({ hints: challenges.showHint(p.id, body.count) }));

  app.get<Id>('/api/challenges/:id/reference', { schema: { params } }, async ({ params: p }) => ({ code: challenges.reference(p.id) }));

  app.get<{ Params: { id: string; run: number } }>('/api/challenges/:id/history/:run', {
    schema: { params: { type: 'object', properties: { ...params.properties, run: number } } },
  }, async ({ params: p }) => ({ code: challenges.oldCode(p.id, p.run) }));

  app.post<Id & { Body: { kind: SetName; code?: string } }>('/api/challenges/:id/runs', {
    schema: { params, body: { ...object({ kind: { enum: SET_NAMES } }), properties: { kind: { enum: SET_NAMES }, code } } },
  }, async ({ params: p, body }) => ({ id: challenges.startRun(p.id, body.kind, body.code).id }));

  app.get<Id>('/api/challenge-runs/:id/events', ({ params: p }, reply) => {
    const run = challenges.run(p.id);
    if (!run) return void reply.code(404).send({ message: 'This run is no longer available.' });
    stream(reply, run, (state) => state.step !== 'running');
  });
}
