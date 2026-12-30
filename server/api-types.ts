// The shapes of the HTTP API, shared with the web app.
import type { Manifest } from './problems/format.ts';
import type { BenchResult, Language, SanitizerName, SanitizerResult, SanitizerStatus, TestStatus } from './runner/types.ts';
import type { RunDiagnostic } from './workspace/view.ts';

export type {
  ChallengeList, ChallengeRow, ChallengeRunState, ChallengeView, PracticeResult, ScoredResult, ScoredRow,
} from './challenges/challenges.ts';
export type { MathsMistake, MathsReply, MathsResult, MathsRun } from './drills/maths-runs.ts';
export type { Level } from './drills/maths.ts';
export type { ProbabilityList, ProbabilityReply, ProbabilityRow, ProbabilitySolution, ProbabilityState, ProbabilityView } from './drills/probability.ts';
export type { AskedQuestion, QuizCounts, QuizFeedback, QuizList, QuizReply, QuizStart, QuizSummary } from './drills/quiz.ts';
export type { StructureList, StructureRow, StructureStep, StructureTry, StructureView } from './drills/structures.ts';
export type { SetName } from './challenges/format.ts';
export type { DaySanitizers } from './challenges/run.ts';
export type {
  InterviewCard, InterviewList, InterviewResult, InterviewView, LastInterview, RunningInterview,
} from './interviews/interviews.ts';
export type { ImportState } from './problems/import.ts';
export type { RunDiagnostic, RunFailure, RunTest } from './workspace/view.ts';
export type {
  BenchBest, Diagram, DiagramClass, DiagramLine, FinishedRun, Notes, RunState, WorkspaceView,
} from './workspace/workspace.ts';
export type { JobKind, Language, ProgressEvent, SanitizerName, SanitizerResult, StepName, TestStatus } from './runner/types.ts';

export type CompilerStatus =
  | { state: 'searching' }
  | { state: 'missing'; message: string }
  | { state: 'found'; version: string; sanitizers: Record<SanitizerName, boolean> };

export type PythonStatus = { state: 'missing'; message: string } | { state: 'found'; version: string };

export type ProblemStatus = 'Not started' | 'In progress' | 'Solved' | 'Draft';

export interface ProblemRow {
  id: string;
  language: Language;
  title: string;
  category: string;
  difficulty: Manifest['difficulty'];
  stagesPassed: number;
  stages: number;
  status: ProblemStatus;
  /** An interview whose stages are not all passed yet. */
  upsolve: boolean;
  /** ISO time of the last submission. */
  lastAttempt: string | null;
}

export interface ProblemList {
  problems: ProblemRow[];
  /** Folders that could not be read. */
  errors: string[];
}

export interface CodeFile {
  path: string;
  content: string;
}

export interface ReviewStage {
  title: string;
  description: string;
  tests: { name: string; code: string; visible: boolean }[];
  hints: string[];
  solution: CodeFile[];
  bench: string | null;
}

/** Everything in a draft, solutions and hidden tests included. Drafts only. */
export interface DraftReview {
  manifest: Manifest;
  starter: (CodeFile & { readOnly: boolean })[];
  support: CodeFile[];
  stages: ReviewStage[];
  compiler: string;
  notChecked: SanitizerName[];
  replacesPublished: boolean;
}

export type SubmissionResult = 'Passed' | 'Tests failed' | 'Sanitizer error' | 'Compile error' | 'Syntax error';

export interface SubmissionRow {
  id: number;
  problemId: string;
  language: Language;
  /** The title of the problem at that time. */
  title: string;
  stage: number;
  /** ISO time. */
  date: string;
  result: SubmissionResult;
  /** false after a compile or syntax error: no test ran. */
  built: boolean;
  passed: number;
  total: number;
  /** null for Python. */
  sanitizers: Record<SanitizerName, { status: SanitizerStatus; errors: number }> | null;
  p50Ns: number | null;
  p99Ns: number | null;
}

export interface SubmissionDetail extends SubmissionRow {
  files: CodeFile[];
  errors: RunDiagnostic[];
  failedTests: { name: string; status: TestStatus }[];
  /** Both are null for Python. */
  reports: Record<SanitizerName, SanitizerResult> | null;
  bench: BenchResult | null;
}

export interface ActivityRow {
  id: number;
  date: string;
  kind: 'draft' | 'stage_passed' | 'solved';
  title: string;
  stage: number | null;
}

/** One language. The other one has a dashboard of its own. */
export interface Dashboard {
  /** The problem to continue with. */
  next: { id: string; title: string; stage: number; stages: number; stageTitle: string; last: SubmissionRow | null } | null;
  submissions: SubmissionRow[];
  categories: { name: string; total: number; solved: number; inProgress: number }[];
  activity: ActivityRow[];
}
