import { randomUUID } from 'node:crypto';
import { existsSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import fastifyStatic from '@fastify/static';
import Fastify, { type FastifyInstance, type FastifyReply } from 'fastify';
import type { CompilerStatus, DraftReview, Language, PythonStatus } from './api-types.ts';
import { Challenges } from './challenges/challenges.ts';
import type { LoadedChallenges } from './challenges/load.ts';
import { challengeRoutes } from './challenges/routes.ts';
import type { Db } from './db.ts';
import { NO_DRILLS, type LoadedDrills } from './drills/load.ts';
import { drillRoutes } from './drills/routes.ts';
import { listProblems, listSubmissions, loadDashboard, loadSubmission, toFiles } from './history.ts';
import { splitTests } from './problems/format.ts';
import { Interviews, type Clock } from './interviews/interviews.ts';
import { interviewRoutes } from './interviews/routes.ts';
import { ImportJob, type ImportState } from './problems/import.ts';
import type { ProblemStore, StoredProblem } from './problems/store.ts';
import { ZIP_LIMITS } from './problems/zip.ts';
import { JobQueue } from './runner/queue.ts';
import type { PythonResult } from './runner/python.ts';
import type { ToolchainResult } from './runner/toolchain.ts';
import type { Limits } from './runner/types.ts';
import { workspaceRoutes } from './workspace/routes.ts';
import { Workspaces } from './workspace/workspace.ts';

export interface AppOptions {
  db: Db;
  store: ProblemStore;
  /** The trading challenges of the repository. */
  challenges?: LoadedChallenges;
  /** The store must use the same ones. */
  interviews?: Interviews;
  drills?: LoadedDrills;
  /** The time for the drills. Tests can change it. */
  clock?: Clock;
  toolchain: Promise<ToolchainResult>;
  /** Looked for when it is needed, so that C++ never waits for it. */
  python: () => Promise<PythonResult>;
  /** The port the browser uses, for checking Host and Origin. */
  port: number;
  limits?: Partial<Limits>;
}

const WEB = fileURLToPath(new URL('../dist/', import.meta.url));
const FINAL_STEPS: ImportState['step'][] = ['invalid', 'failed', 'ready', 'cancelled', 'error'];
const KEPT_IMPORTS = 20;

function toReview(problem: StoredProblem, replacesPublished: boolean): DraftReview {
  const { manifest, verification } = problem;
  return {
    manifest,
    starter: toFiles(problem.starter).map((f) => ({ ...f, readOnly: manifest.readOnly.includes(f.path) })),
    support: toFiles(problem.support),
    stages: problem.stages.map((s) => ({
      title: s.title, description: s.description, hints: s.hints,
      tests: [
        ...splitTests(s.visibleTests, manifest.language).map((t) => ({ ...t, visible: true })),
        ...splitTests(s.hiddenTests ?? '', manifest.language).map((t) => ({ ...t, visible: false })),
      ],
      solution: toFiles(s.solution), bench: s.bench ?? null,
    })),
    compiler: verification.compiler, notChecked: verification.notChecked, replacesPublished,
  };
}

/** Sends state changes to the browser as server-sent events, starting with the current one. */
function stream<T>(
  reply: FastifyReply, source: { state: T; subscribe(listener: (state: T) => void): () => void }, isFinal: (state: T) => boolean,
): void {
  reply.hijack();
  const { raw } = reply;
  raw.writeHead(200, { 'Content-Type': 'text/event-stream', 'Cache-Control': 'no-store', 'X-Accel-Buffering': 'no' });
  const send = (state: T): void => {
    raw.write(`data: ${JSON.stringify(state)}\n\n`);
    if (isFinal(state)) raw.end();
  };
  const stop = source.subscribe(send);
  raw.on('close', stop);
  send(source.state);
}

export function buildApp({ db, store, challenges: loaded = { challenges: new Map(), skipped: [] }, interviews = new Interviews(db), drills = NO_DRILLS, clock = Date.now, toolchain, python, port, limits }: AppOptions): FastifyInstance {
  const app = Fastify({ bodyLimit: 2 * 1024 * 1024, forceCloseConnections: true });
  const queue = new JobQueue();
  const workspaces = new Workspaces({ db, store, interviews, queue, toolchain, python, ...(limits ? { limits } : {}) });
  const challenges = new Challenges({ db, loaded, queue, toolchain, python, ...(limits ? { limits } : {}) });
  const imports = new Map<string, ImportJob>();
  const hosts = [`127.0.0.1:${port}`, `localhost:${port}`];

  let compiler: CompilerStatus = { state: 'searching' };
  void toolchain.then((found) => {
    compiler = found.ok
      ? { state: 'found', version: found.toolchain.version, sanitizers: found.toolchain.sanitizers }
      : { state: 'missing', message: found.message };
  });

  // Importing runs code, so other websites must not reach this server. A page
  // elsewhere sends its own Origin, and DNS rebinding shows up in Host.
  app.addHook('onRequest', async (request, reply) => {
    const { host, origin } = request.headers;
    const allowed = host !== undefined && hosts.includes(host) &&
      (origin === undefined || hosts.some((h) => origin === `http://${h}`));
    if (!allowed) return reply.code(403).send({ message: 'Requests from other addresses are not allowed.' });
    reply.headers({
      'X-Content-Type-Options': 'nosniff',
      'Referrer-Policy': 'no-referrer',
      'Content-Security-Policy': "default-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; font-src 'self' data:; worker-src 'self' blob:; frame-ancestors 'none'",
    });
  });
  app.setErrorHandler<Error & { statusCode?: number }>((error, _request, reply) => {
    const code = error.statusCode ?? 500;
    if (code >= 500) console.error(error);
    return reply.code(code).send({ message: code === 413 ? 'The file is too large.' : error.message });
  });
  const notFound = (reply: FastifyReply, message: string) => reply.code(404).send({ message });

  app.get('/api/compiler', (): CompilerStatus => compiler);

  app.get('/api/python', async (): Promise<PythonStatus> => {
    const found = await python();
    return found.ok ? { state: 'found', version: found.python.version } : { state: 'missing', message: found.message };
  });

  app.get('/api/problems', () => listProblems(db, store, interviews));
  app.get<{ Querystring: { language: Language } }>('/api/dashboard', {
    schema: { querystring: { type: 'object', properties: { language: { enum: ['cpp', 'python'], default: 'cpp' } } } },
  }, ({ query }) => loadDashboard(db, store, interviews, query.language));
  app.get('/api/submissions', () => listSubmissions(db, interviews));
  app.get<{ Params: { id: number } }>('/api/submissions/:id', {
    schema: { params: { type: 'object', properties: { id: { type: 'integer', minimum: 1 } } } },
  }, ({ params }, reply) => loadSubmission(db, params.id, interviews) ?? notFound(reply, 'There is no submission with this number.'));

  const ID = { params: { type: 'object', properties: { id: { type: 'string', pattern: '^[a-z0-9]+(-[a-z0-9]+)*$', maxLength: 64 } } } };
  app.get<{ Params: { id: string } }>('/api/drafts/:id', { schema: ID }, async ({ params }, reply) => {
    const draft = await store.load('drafts', params.id);
    return draft ? toReview(draft, store.has('problems', params.id)) : notFound(reply, 'There is no draft with this id.');
  });
  app.post<{ Params: { id: string } }>('/api/drafts/:id/publish', { schema: ID }, async ({ params }, reply) => {
    if (!store.has('drafts', params.id)) return notFound(reply, 'There is no draft with this id.');
    if (store.isReserved(params.id)) return reply.code(409).send({ message: 'The id of this problem is reserved, so it cannot be published now.' });
    if (workspaces.isRunning(params.id))
      return reply.code(409).send({ message: 'The published version is running. Publish again when it is finished.' });
    await store.publish(params.id);
    workspaces.forgetRun(params.id);
    return { ok: true };
  });
  app.delete<{ Params: { id: string } }>('/api/drafts/:id', { schema: ID }, async ({ params }) => {
    await store.discardDraft(params.id);
    return { ok: true };
  });

  void workspaces.resume();

  workspaceRoutes(app, workspaces, stream);
  challengeRoutes(app, challenges, stream);
  interviewRoutes(app, interviews, store, { toolchain, python });
  drillRoutes(app, db, drills, clock);

  app.addContentTypeParser('application/zip', { parseAs: 'buffer', bodyLimit: ZIP_LIMITS.archiveBytes }, (_request, body, done) => done(null, body));
  app.post('/api/imports', { bodyLimit: ZIP_LIMITS.archiveBytes }, async (request, reply) => {
    if (!Buffer.isBuffer(request.body)) return reply.code(415).send({ message: 'Send a zip file.' });
    const id = randomUUID();
    const job = new ImportJob({ store, queue, toolchain, python, ...(limits ? { limits } : {}) });
    imports.set(id, job);
    for (const [old, { state }] of imports)
      if (imports.size > KEPT_IMPORTS && FINAL_STEPS.includes(state.step)) imports.delete(old);
    void job.start(request.body);
    return { id };
  });
  app.get<{ Params: { id: string } }>('/api/imports/:id/events', ({ params }, reply) => {
    const job = imports.get(params.id);
    if (!job) return void notFound(reply, 'This import is no longer available.');
    stream(reply, job, (state) => FINAL_STEPS.includes(state.step));
  });
  app.post<{ Params: { id: string }; Body: { answer: 'replace' | 'cancel' } }>('/api/imports/:id/decide', {
    schema: { body: { type: 'object', required: ['answer'], properties: { answer: { enum: ['replace', 'cancel'] } } } },
  }, async ({ params, body }, reply) => {
    const job = imports.get(params.id);
    if (!job) return notFound(reply, 'This import is no longer available.');
    if (job.state.step !== 'exists') return reply.code(409).send({ message: 'This import is not waiting for a decision.' });
    void job.decide(body.answer);
    return { ok: true };
  });

  if (existsSync(WEB)) app.register(fastifyStatic, { root: WEB });
  app.setNotFoundHandler((request, reply) => {
    // Every other address belongs to the web app, which has its own routes.
    if (request.method !== 'GET' || request.url.startsWith('/api/') || !existsSync(WEB)) return notFound(reply, 'Not found.');
    return reply.sendFile('index.html');
  });
  return app;
}
