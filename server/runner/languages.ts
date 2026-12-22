// Chooses the runner for the language of a problem. There is no way from one language to the other.
import { runPythonJob, type PythonResult } from './python.ts';
import { runJob } from './runner.ts';
import type { ToolchainResult } from './toolchain.ts';
import type { JobKind, JobResult, JobSpec, Language, Limits, ProgressEvent } from './types.ts';

export const LANGUAGE_NAMES: Record<Language, string> = { cpp: 'C++', python: 'Python' };

/** What this computer has for running problems. */
export interface Environments {
  /** Looking for a compiler takes a few seconds, so this may still be pending. */
  toolchain: ToolchainResult | Promise<ToolchainResult>;
  python: () => Promise<PythonResult>;
}

export interface Runner {
  language: Language;
  /** The compiler or the Python, for people. */
  version: string;
  run: (spec: JobSpec, kind: JobKind, report: (event: ProgressEvent) => void, limits: Partial<Limits>) => Promise<JobResult>;
}

/** Only looks for what this language needs. */
export async function findRunner(language: Language, { toolchain, python }: Environments): Promise<{ ok: true; runner: Runner } | { ok: false; message: string }> {
  if (language === 'python') {
    const found = await python();
    if (!found.ok) return found;
    const { version, packages } = found.python;
    return { ok: true, runner: { language, version: `${version}, ${packages}`, run: (spec, kind, report, limits) => runPythonJob(spec, kind, found.python, report, limits) } };
  }
  const found = await toolchain;
  if (!found.ok) return found;
  return { ok: true, runner: { language, version: found.toolchain.version, run: (spec, kind, report, limits) => runJob(spec, kind, found.toolchain, report, limits) } };
}
