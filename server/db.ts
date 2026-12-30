import { mkdirSync } from 'node:fs';
import { join } from 'node:path';
import Database from 'better-sqlite3';
import type { Language } from './runner/types.ts';

/**
 * Problems live in folders, so nothing here points at them with a foreign key.
 * A submission keeps its own copy of the titles, code and results, and stays
 * readable after its problem has been replaced.
 */
const MIGRATIONS = [`
  -- One row per problem that was started.
  CREATE TABLE progress (
    problem_id    TEXT PRIMARY KEY,
    stages_passed INTEGER NOT NULL DEFAULT 0,
    updated_at    TEXT NOT NULL
  );
  -- The user's current code. Read-only files are never stored here.
  CREATE TABLE code (
    problem_id TEXT NOT NULL,
    path       TEXT NOT NULL,
    content    TEXT NOT NULL,
    updated_at TEXT NOT NULL,
    PRIMARY KEY (problem_id, path)
  );
  CREATE TABLE hints (
    problem_id TEXT NOT NULL,
    stage      INTEGER NOT NULL,
    shown      INTEGER NOT NULL,
    PRIMARY KEY (problem_id, stage)
  );
  CREATE TABLE notes (
    problem_id TEXT PRIMARY KEY,
    text       TEXT NOT NULL,
    diagram    TEXT NOT NULL,
    updated_at TEXT NOT NULL
  );
  CREATE TABLE submissions (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    problem_id     TEXT NOT NULL,
    problem_title  TEXT NOT NULL,
    stage          INTEGER NOT NULL,
    stage_title    TEXT NOT NULL,
    created_at     TEXT NOT NULL,
    outcome        TEXT NOT NULL,
    tests_passed   INTEGER NOT NULL,
    tests_total    INTEGER NOT NULL,
    p50_ns         REAL,
    p99_ns         REAL,
    ops_per_second REAL,
    -- Benchmarks are only comparable when this is the same.
    bench_hash     TEXT,
    files          TEXT NOT NULL,
    result         TEXT NOT NULL
  );
  CREATE INDEX submissions_by_problem ON submissions (problem_id, id);
  CREATE TABLE activity (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    created_at    TEXT NOT NULL,
    kind          TEXT NOT NULL CHECK (kind IN ('draft', 'stage_passed', 'solved')),
    problem_id    TEXT NOT NULL,
    problem_title TEXT NOT NULL,
    stage         INTEGER
  );
`, `
  -- Everything before this was C++.
  ALTER TABLE submissions ADD COLUMN language TEXT NOT NULL DEFAULT 'cpp' CHECK (language IN ('cpp', 'python'));
  ALTER TABLE activity ADD COLUMN language TEXT NOT NULL DEFAULT 'cpp' CHECK (language IN ('cpp', 'python'));
`, `
  -- Trading challenges. The user's current strategy:
  CREATE TABLE challenge_code (
    challenge_id TEXT PRIMARY KEY,
    content      TEXT NOT NULL,
    updated_at   TEXT NOT NULL
  );
  CREATE TABLE challenge_hints (
    challenge_id TEXT PRIMARY KEY,
    shown        INTEGER NOT NULL
  );
  -- Practice runs are not stored. Without points, the run ended with an error.
  CREATE TABLE challenge_runs (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    challenge_id TEXT NOT NULL,
    kind         TEXT NOT NULL CHECK (kind IN ('score', 'final')),
    created_at   TEXT NOT NULL,
    points       REAL,
    result       REAL,
    ms           REAL,
    error        TEXT NOT NULL,
    code         TEXT NOT NULL
  );
  CREATE INDEX challenge_runs_by_challenge ON challenge_runs (challenge_id, id);
  -- Only one final run with a result.
  CREATE UNIQUE INDEX one_final_run ON challenge_runs (challenge_id) WHERE kind = 'final' AND points IS NOT NULL;
`, `
  -- One row per interview that was started. Whether it is over follows from these times and its submissions.
  CREATE TABLE interviews (
    problem_id TEXT PRIMARY KEY,
    number     INTEGER NOT NULL,
    language   TEXT NOT NULL CHECK (language IN ('cpp', 'python')),
    minutes    INTEGER NOT NULL,
    stages     INTEGER NOT NULL,
    started_at TEXT NOT NULL,
    ends_at    TEXT NOT NULL,
    gave_up_at TEXT,
    reflection TEXT NOT NULL DEFAULT ''
  );
  -- Submissions that were sent during an interview. Without "passed", the tests are not finished.
  CREATE TABLE interview_submissions (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    problem_id TEXT NOT NULL,
    stage      INTEGER NOT NULL,
    sent_at    TEXT NOT NULL,
    files      TEXT NOT NULL,
    passed     INTEGER
  );
  CREATE INDEX interview_submissions_by_problem ON interview_submissions (problem_id, id);

  -- Drills. A question without a row is new. "due_day" is a local date such as 2026-01-31.
  CREATE TABLE quiz_boxes (
    question_id TEXT PRIMARY KEY,
    box         INTEGER NOT NULL CHECK (box BETWEEN 0 AND 5),
    due_day     TEXT NOT NULL,
    answered_at TEXT NOT NULL
  );
  -- Every try is kept. The ticks are lists of true and false, and null until they are given.
  CREATE TABLE structure_tries (
    id            INTEGER PRIMARY KEY AUTOINCREMENT,
    scenario_id   TEXT NOT NULL,
    created_at    TEXT NOT NULL,
    answer        TEXT NOT NULL,
    ticks         TEXT,
    change_answer TEXT,
    change_ticks  TEXT
  );
  CREATE INDEX structure_tries_by_scenario ON structure_tries (scenario_id, id);
  CREATE TABLE probability (
    problem_id TEXT PRIMARY KEY,
    hint_shown INTEGER NOT NULL DEFAULT 0,
    -- null while it is open
    result     TEXT CHECK (result IN ('solved', 'solved_with_hint', 'shown')),
    updated_at TEXT NOT NULL
  );
  CREATE TABLE maths_runs (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    created_at TEXT NOT NULL,
    level      INTEGER NOT NULL,
    minutes    INTEGER NOT NULL,
    correct    INTEGER NOT NULL,
    wrong      INTEGER NOT NULL,
    skipped    INTEGER NOT NULL,
    mistakes   TEXT NOT NULL
  );
`];

export type Db = Database.Database;

export function openDatabase(dataDir: string): Db {
  mkdirSync(dataDir, { recursive: true });
  const db = new Database(join(dataDir, 'quantdevprep.db'));
  db.pragma('journal_mode = WAL');
  db.pragma('busy_timeout = 5000');
  const migrate = db.transaction(() => {
    const version = db.pragma('user_version', { simple: true }) as number;
    if (version > MIGRATIONS.length)
      throw new Error('The database was created by a newer version of QuantDevPrep.');
    for (const sql of MIGRATIONS.slice(version)) db.exec(sql);
    db.pragma(`user_version = ${MIGRATIONS.length}`);
  });
  migrate.immediate();
  return db;
}

export function addActivity(
  db: Db, language: Language, kind: 'draft' | 'stage_passed' | 'solved', problemId: string, title: string, stage: number | null = null,
): void {
  db.prepare('INSERT INTO activity (created_at, language, kind, problem_id, problem_title, stage) VALUES (?, ?, ?, ?, ?, ?)')
    .run(new Date().toISOString(), language, kind, problemId, title, stage);
}
