import type { LoadedInterviews } from '../../server/interviews/load.ts';
import { INTERVIEW_CATEGORY } from '../../server/interviews/load.ts';
import { parseProblem } from '../../server/problems/format.ts';
import { dummyFiles, dummyManifest } from './problem.ts';
import { pythonFiles, pythonManifest } from './python-problem.ts';

/** Texts that nobody may see before the interview begins. */
export const SECRETS = ['iv-secret', 'Secret Sum', 'Secret Fruit', 'tiny library', 'Add two numbers', 'Count fruit', 'Test Only', 'src/add.cpp', 'basket.py'];

/** Interview 1 is in C++ with 2 stages, interview 2 in Python. */
export function dummyInterviews(minutes = 30): LoadedInterviews {
  const problems = [
    { ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), id: 'iv-secret-sum', title: 'Secret Sum', checks: { asan: false, ubsan: false, tsan: false, benchmark: false } }) },
    { ...pythonFiles(), 'problem.json': JSON.stringify({ ...pythonManifest(), id: 'iv-secret-fruit', title: 'Secret Fruit' }) },
  ].map((files) => {
    const { 'stages/02/bench.cpp': _, ...rest } = files as Record<string, string>;
    const { problem, issues } = parseProblem(new Map(Object.entries(rest)));
    if (!problem) throw new Error(JSON.stringify(issues));
    return { ...problem, manifest: { ...problem.manifest, category: INTERVIEW_CATEGORY } };
  });
  return { interviews: problems.map((problem, i) => ({ number: i + 1, minutes, problem })), errors: [], invalid: [] };
}
