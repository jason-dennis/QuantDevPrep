import type { FastifyInstance, FastifyReply } from 'fastify';
import type { JobKind } from '../runner/types.ts';
import type { Notes, Workspaces } from './workspace.ts';

const id = { type: 'string', pattern: '^[a-z0-9]+(-[a-z0-9]+)*$', maxLength: 64 };
export const params = { type: 'object', properties: { id } };
export const object = (properties: Record<string, object>) =>
  ({ type: 'object', required: Object.keys(properties), additionalProperties: false, properties });
const files = { type: 'object', maxProperties: 500, additionalProperties: { type: 'string' } };
const stage = { type: 'integer', minimum: 1, maximum: 99 };
const text = (maxLength: number) => ({ type: 'string', maxLength });
const position = { type: 'number', minimum: 0, maximum: 5000 };
const number = { type: 'integer', minimum: 1 };
const notes = object({
  text: text(200_000),
  diagram: object({
    classes: {
      type: 'array', maxItems: 200,
      items: object({ id: number, x: position, y: position, name: text(200), fields: text(5000), methods: text(5000) }),
    },
    lines: { type: 'array', maxItems: 1000, items: object({ from: number, to: number, kind: { enum: ['inheritance', 'composition'] } }) },
  }),
});

/** Sends every new state to the browser. */
export type Stream = <T>(reply: FastifyReply, source: { state: T; subscribe(listener: (state: T) => void): () => void }, isFinal: (state: T) => boolean) => void;

export function workspaceRoutes(
  app: FastifyInstance, workspaces: Workspaces,
  stream: Stream,
): void {
  type Id = { Params: { id: string } };
  app.get<Id>('/api/problems/:id', { schema: { params } }, ({ params: p }) => workspaces.view(p.id));

  app.put<Id & { Body: { files: Record<string, string> } }>('/api/problems/:id/code', { schema: { params, body: object({ files }) } },
    async ({ params: p, body }) => {
      await workspaces.saveCode(p.id, body.files);
      return { ok: true };
    });

  app.put<Id & { Body: Notes }>('/api/problems/:id/notes', { schema: { params, body: notes } }, async ({ params: p, body }) => {
    await workspaces.saveNotes(p.id, body);
    return { ok: true };
  });

  app.post<Id & { Body: { stage: number; count: number } }>('/api/problems/:id/hints', { schema: { params, body: object({ stage, count: stage }) } },
    async ({ params: p, body }) => ({ hints: await workspaces.showHint(p.id, body.stage, body.count) }));

  app.get<Id & { Querystring: { stage: number } }>('/api/problems/:id/solution', { schema: { params, querystring: object({ stage }) } },
    async ({ params: p, query }) => ({ files: await workspaces.solution(p.id, query.stage) }));

  app.post<Id & { Body: { kind: JobKind; files: Record<string, string> } }>('/api/problems/:id/runs', {
    schema: { params, body: object({ kind: { enum: ['run', 'submit'] }, files }) },
  }, async ({ params: p, body }) => ({ id: (await workspaces.startRun(p.id, body.kind, body.files)).id }));

  app.get<Id>('/api/runs/:id/events', ({ params: p }, reply) => {
    const run = workspaces.run(p.id);
    if (!run) return void reply.code(404).send({ message: 'This run is no longer available.' });
    stream(reply, run, (state) => state.step !== 'running');
  });
}
