import { mkdtemp, rm } from 'node:fs/promises';
import { createServer, type AddressInfo } from 'node:net';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buildApp } from '../server/app.ts';
import type { LoadedDrills } from '../server/drills/load.ts';
import { Interviews, type Clock } from '../server/interviews/interviews.ts';
import type { LoadedInterviews } from '../server/interviews/load.ts';
import type { LoadedChallenges } from '../server/challenges/load.ts';
import { openDatabase, type Db } from '../server/db.ts';
import { parseProblem, type Problem } from '../server/problems/format.ts';
import { ProblemStore } from '../server/problems/store.ts';
import type { PythonResult } from '../server/runner/python.ts';
import type { ToolchainResult } from '../server/runner/toolchain.ts';
import type { Language } from '../server/runner/types.ts';
import type { RunView } from '../server/workspace/view.ts';
import { dummyFiles, dummyManifest } from './dummy/problem.ts';
import { pythonFiles, pythonManifest } from './dummy/python-problem.ts';

export const freePort = (): Promise<number> => new Promise((resolve) => {
  const probe = createServer().listen(0, '127.0.0.1', () => {
    const { port } = probe.address() as AddressInfo;
    probe.close(() => resolve(port));
  });
});

type Change = Omit<Partial<RunView>, 'sanitizers'> & {
  sanitizers?: Partial<NonNullable<RunView['sanitizers']>>;
  language?: Language;
  id?: string; title?: string; stage?: number; date?: string; files?: Record<string, string>;
};

/** Adds a submission as if it had been run. It passes unless `change` says otherwise. */
export function addSubmission(db: Db, change: Change = {}): number {
  const { id = 'dummy-add', title = 'Dummy Add', stage = 1, date = new Date().toISOString(), files = { 'src/add.cpp': '// code\n' }, sanitizers, language = 'cpp', ...result } = change;
  const clean = { status: 'clean' as const, message: '', reports: [] };
  const view: RunView = {
    passed: true, compile: { ok: true, command: 'c++', ms: 1, diagnostics: [] }, ms: 1, 
    tests: [{ name: 'one', hidden: false, status: 'passed', ms: 1, message: '', failures: [], source: '', output: '' }],
    ...(language === 'cpp' ? { bench: { status: 'disabled' as const, message: '' }, sanitizers: { asan: clean, ubsan: clean, tsan: clean, ...sanitizers } } : {}), ...result,
  };
  const metrics = view.bench?.metrics;
  return Number(db.prepare(`INSERT INTO submissions
    (problem_id, language, problem_title, stage, stage_title, created_at, outcome, tests_passed, tests_total, p50_ns, p99_ns, ops_per_second, files, result)
    VALUES (?, ?, ?, ?, '', ?, ?, ?, ?, ?, ?, ?, ?, ?)`).run(
    id, language, title, stage, date, view.passed ? 'passed' : 'failed', view.tests.filter((t) => t.status === 'passed').length, view.tests.length || 3,
    metrics?.p50Ns ?? null, metrics?.p99Ns ?? null, metrics?.opsPerSecond ?? null, JSON.stringify(files), JSON.stringify(view),
  ).lastInsertRowid);
}

export interface MoreContent { interviews?: LoadedInterviews; drills?: LoadedDrills; clock?: Clock }

/** The whole server on a temporary data folder. */
export async function testServer(
  toolchain: Promise<ToolchainResult>, bundled = new Map<string, Problem>(),
  python: () => Promise<PythonResult> = () => Promise.resolve({ ok: false, message: 'No Python for problems' }),
  challenges?: LoadedChallenges, { interviews: loaded, drills, clock }: MoreContent = {},
) {
  const dataDir = await mkdtemp(join(tmpdir(), 'quantdevprep-data-'));
  const db = openDatabase(dataDir);
  const interviews = new Interviews(db, loaded, clock);
  const store = new ProblemStore(dataDir, db, new Map([...bundled, ...(loaded?.interviews ?? []).map(({ problem }) => [problem.manifest.id, problem] as const)]), (id) => interviews.access(id));
  await store.open();
  const port = await freePort();
  const build = () => buildApp({ db, store, interviews, toolchain, python, port, ...(challenges ? { challenges } : {}), ...(drills ? { drills } : {}), ...(clock ? { clock } : {}) });
  let app = build();
  /** A new app with the same data, as after a restart. */
  const restart = async (): Promise<void> => {
    await app.close();
    app = build();
  };
  /** Saves a variation of the dummy problem without running its code. */
  const addDraft = async (change: Partial<ReturnType<typeof dummyManifest>>): Promise<void> => {
    const files = new Map(Object.entries({ ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), ...change }) }));
    const { problem, issues } = parseProblem(files);
    if (!problem) throw new Error(JSON.stringify(issues));
    await store.saveDraft(problem, files, { verifiedAt: '', compiler: 'test', notChecked: [], stages: [] });
  };
  const addPythonDraft = async (change: Partial<ReturnType<typeof pythonManifest>> = {}): Promise<void> => {
    const files = new Map(Object.entries({ ...pythonFiles(), 'problem.json': JSON.stringify({ ...pythonManifest(), ...change }) }));
    const { problem, issues } = parseProblem(files);
    if (!problem) throw new Error(JSON.stringify(issues));
    await store.saveDraft(problem, files, { verifiedAt: '', compiler: 'test', notChecked: [], stages: [] });
  };
  const close = async (): Promise<void> => {
    await app.close();
    db.close();
    await rm(dataDir, { recursive: true, force: true });
  };
  return { get app() { return app; }, restart, db, store, port, addDraft, addPythonDraft, close };
}
