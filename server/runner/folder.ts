import { readdir, readFile } from 'node:fs/promises';
import { join, relative } from 'node:path';
import type { JobSpec } from './types.ts';

/** Reads the simple folder layout of the command-line runner. */
export async function readFolder(dir: string): Promise<JobSpec> {
  const files: Record<string, string> = {};
  const support: Record<string, string> = {};
  const special: Record<string, string> = {};
  const entries = await readdir(dir, { recursive: true, withFileTypes: true });
  for (const entry of entries) {
    if (!entry.isFile() || entry.name.startsWith('.')) continue;
    const path = join(entry.parentPath, entry.name);
    const name = relative(dir, path);
    const text = await readFile(path, 'utf8');
    if (['visible.cpp', 'hidden.cpp', 'bench.cpp'].includes(name)) special[name] = text;
    else if (name.startsWith('support/')) support[name.slice('support/'.length)] = text;
    else files[name] = text;
  }
  if (special['visible.cpp'] === undefined) throw new Error(`${dir} has no visible.cpp`);
  return {
    language: 'cpp', files, support, visibleTests: special['visible.cpp'],
    hiddenTests: special['hidden.cpp'], bench: special['bench.cpp'],
    checks: { asan: true, ubsan: true, tsan: true, benchmark: true },
  };
}
