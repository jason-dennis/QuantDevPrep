// What was submitted and how far the user is: Problems, Submissions and Dashboard.
import type {
  ActivityRow, CodeFile, Dashboard, Language, ProblemList, ProblemRow, SanitizerName, SubmissionDetail, SubmissionResult, SubmissionRow,
} from './api-types.ts';
import type { Db } from './db.ts';
import type { Problem } from './problems/format.ts';
import type { Interviews } from './interviews/interviews.ts';
import type { ProblemStore } from './problems/store.ts';
import type { SanitizerStatus } from './runner/types.ts';
import type { RunView } from './workspace/view.ts';

const RECENT_SUBMISSIONS = 9;
const RECENT_ACTIVITY = 7;

export const toFiles = (files: Record<string, string>): CodeFile[] =>
  Object.entries(files).map(([path, content]) => ({ path, content })).sort((a, b) => a.path.localeCompare(b.path, 'en'));

export async function listProblems(db: Db, store: ProblemStore, interviews: Interviews): Promise<ProblemList> {
  const [published, drafts] = await Promise.all([store.list('problems'), store.list('drafts')]);
  const progress = new Map((db.prepare('SELECT problem_id AS id, stages_passed AS passed FROM progress').all() as
    { id: string; passed: number }[]).map((r) => [r.id, r.passed]));
  const attempts = new Map((db.prepare('SELECT problem_id AS id, max(created_at) AS last FROM submissions GROUP BY problem_id').all() as
    { id: string; last: string }[]).map((r) => [r.id, r.last]));
  const row = ({ manifest: m }: Problem, draft: boolean): ProblemRow => {
    const passed = draft ? 0 : Math.min(progress.get(m.id) ?? 0, m.stages.length);
    const solved = passed === m.stages.length;
    return {
      id: m.id, language: m.language, title: m.title, category: m.category, difficulty: m.difficulty,
      stagesPassed: passed, stages: m.stages.length,
      status: draft ? 'Draft' : solved ? 'Solved'
        : progress.has(m.id) || attempts.has(m.id) ? 'In progress' : 'Not started',
      upsolve: !draft && !solved && interviews.isInterview(m.id),
      lastAttempt: draft ? null : attempts.get(m.id) ?? null,
    };
  };
  return {
    problems: [...published.problems.map((p) => row(p, false)), ...drafts.problems.map((p) => row(p, true))],
    errors: [...published.errors, ...drafts.errors],
  };
}

const SANITIZERS: SanitizerName[] = ['asan', 'ubsan', 'tsan'];
/** The list only needs a few fields of each stored result, so SQLite picks them out. */
const SELECT_ROWS = `
  SELECT id, problem_id AS problemId, language, problem_title AS title, stage, created_at AS date, outcome,
    tests_passed AS passed, tests_total AS total, p50_ns AS p50Ns, p99_ns AS p99Ns, result ->> '$.compile.ok' AS built,
    ${SANITIZERS.map((s) => `result ->> '$.sanitizers.${s}.status' AS ${s}, json_array_length(result, '$.sanitizers.${s}.reports') AS ${s}Errors`).join(', ')}
  FROM submissions`;

type StoredRow = Omit<SubmissionRow, 'result' | 'built' | 'sanitizers'> & { outcome: string; built: number }
  & Record<SanitizerName, SanitizerStatus> & Record<`${SanitizerName}Errors`, number>;

function toRow(r: StoredRow): SubmissionRow {
  const { id, problemId, language, title, stage, date, passed, total, p50Ns, p99Ns } = r;
  const common = { id, problemId, language, title, stage, date, built: !!r.built, passed, total, p50Ns, p99Ns };
  if (language === 'python')
    return { ...common, sanitizers: null, result: r.outcome === 'passed' ? 'Passed' : r.built ? 'Tests failed' : 'Syntax error' };
  const sanitizers = Object.fromEntries(SANITIZERS.map((s) => [s, { status: r[s], errors: r[`${s}Errors`] }])) as SubmissionRow['sanitizers'];
  // A memory error is usually why the tests fail as well, so it is named first.
  const result: SubmissionResult = r.outcome === 'passed' ? 'Passed' : !r.built ? 'Compile error'
    : SANITIZERS.some((s) => r[s] === 'errors') || r.passed === r.total ? 'Sanitizer error' : 'Tests failed';
  return { ...common, sanitizers, result };
}

/** Newest first. Those of a running interview are not listed, because its title is still a secret. */
export function listSubmissions(db: Db, interviews: Interviews): SubmissionRow[] {
  return (db.prepare(`${SELECT_ROWS} WHERE problem_id IS NOT ? ORDER BY id DESC`).all(interviews.runningId()) as StoredRow[]).map(toRow);
}

export function loadSubmission(db: Db, id: number, interviews: Interviews): SubmissionDetail | null {
  const row = db.prepare(`${SELECT_ROWS} WHERE id = ?`).get(id) as StoredRow | undefined;
  if (!row || row.problemId === interviews.runningId()) return null;
  const { files, result } = db.prepare('SELECT files, result FROM submissions WHERE id = ?').get(id) as { files: string; result: string };
  const { compile, tests, sanitizers, bench } = JSON.parse(result) as RunView;
  return {
    ...toRow(row), files: toFiles(JSON.parse(files) as Record<string, string>),
    errors: compile.diagnostics.filter((d) => d.kind === 'error'),
    failedTests: tests.filter((t) => t.status !== 'passed').map(({ name, status }) => ({ name, status })),
    reports: sanitizers ?? null, bench: bench ?? null,
  };
}

/** The problem the user worked on last, unless it is solved. */
function toContinue(db: Db, problems: ProblemRow[], titles: Map<string, string[]>): Dashboard['next'] {
  const times = db.prepare(`
    SELECT id FROM (
      SELECT problem_id AS id, updated_at AS time FROM progress
      UNION ALL SELECT problem_id, updated_at FROM code
      UNION ALL SELECT problem_id, created_at FROM submissions
    ) GROUP BY id ORDER BY max(time) DESC`).all() as { id: string }[];
  const problem = times.map(({ id }) => problems.find((p) => p.id === id && p.status === 'In progress')).find((p) => p !== undefined);
  if (!problem) return null;
  const last = db.prepare(`${SELECT_ROWS} WHERE problem_id = ? ORDER BY id DESC LIMIT 1`).get(problem.id) as StoredRow | undefined;
  const stage = problem.stagesPassed + 1;
  return {
    id: problem.id, title: problem.title, stage, stages: problem.stages, stageTitle: titles.get(problem.id)![stage - 1]!,
    last: last ? toRow(last) : null,
  };
}

export async function loadDashboard(db: Db, store: ProblemStore, interviews: Interviews, language: Language): Promise<Dashboard> {
  const [{ problems: all }, published] = await Promise.all([listProblems(db, store, interviews), store.list('problems')]);
  const problems = all.filter((p) => p.language === language && p.status !== 'Draft');
  const titles = new Map(published.problems.map(({ manifest: m }) => [m.id, m.stages.map((s) => s.title)]));
  const categories = [...new Set(problems.map((p) => p.category))].sort((a, b) => a.localeCompare(b, 'en')).map((name) => {
    const own = problems.filter((p) => p.category === name);
    const number = (status: ProblemRow['status']): number => own.filter((p) => p.status === status).length;
    return { name, total: own.length, solved: number('Solved'), inProgress: number('In progress') };
  });
  const running = interviews.runningId();
  return {
    next: toContinue(db, problems, titles),
    submissions: (db.prepare(`${SELECT_ROWS} WHERE language = ? AND problem_id IS NOT ? ORDER BY id DESC LIMIT ?`).all(language, running, RECENT_SUBMISSIONS) as StoredRow[]).map(toRow),
    categories,
    activity: db.prepare('SELECT id, created_at AS date, kind, problem_title AS title, stage FROM activity WHERE language = ? AND problem_id IS NOT ? ORDER BY id DESC LIMIT ?')
      .all(language, running, RECENT_ACTIVITY) as ActivityRow[],
  };
}
