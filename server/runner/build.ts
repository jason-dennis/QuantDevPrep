// Compiles and links one C++ program. Problems and trading challenges both use it.
import { mkdir } from 'node:fs/promises';
import { availableParallelism } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { linkDiagnostic, parseDiagnostics } from './diagnostics.ts';
import { runProcess, type ProcessResult } from './process.ts';
import type { Toolchain } from './toolchain.ts';
import type { CompileResult } from './types.ts';

export const HEADERS = fileURLToPath(new URL('../../cpp', import.meta.url));

export interface BuildOptions {
  /** The folder for the results, inside `temp`. */
  name: string;
  sources: string[];
  flags: string[];
  /** The flags that the user sees. */
  shownFlags: string[];
  include: string[];
  cwd: string;
  temp: string;
  timeoutMs: number;
  /** Removes temporary folders from text for the user. */
  clean: (text: string) => string;
}

export type CppBuild = CompileResult & { program: string };

export async function buildCpp({ command }: Toolchain, options: BuildOptions): Promise<CppBuild> {
  const { sources, clean, timeoutMs } = options;
  const base = ['-std=c++20', ...options.flags];
  const include = [...options.include, '-isystem', HEADERS];
  const out = join(options.temp, options.name);
  await mkdir(out);
  const start = performance.now();
  const limits = { cwd: options.cwd, timeoutMs, outputBytes: 256 * 1024 };

  const results: ProcessResult[] = [];
  const objects = sources.map((_, i) => join(out, `${i}.o`));
  let next = 0;
  const worker = async (): Promise<void> => {
    for (let i = next++; i < sources.length; i = next++) {
      results[i] = await runProcess(command, [
        ...base, ...include, '-fdiagnostics-color=never', '-c', sources[i]!, '-o', objects[i]!,
      ], limits);
    }
  };
  await Promise.all(Array.from({ length: Math.min(4, availableParallelism()) }, worker));

  let output = results.map((r) => r.startError || r.stderr).join('');
  let timedOut = results.some((r) => r.timedOut);
  let ok = results.every((r) => r.code === 0);
  const diagnostics = parseDiagnostics(output);
  const program = join(out, 'program');
  if (ok) {
    const link = await runProcess(command, [...base, ...objects, '-o', program], limits);
    ok = link.code === 0;
    timedOut = link.timedOut;
    output += link.stderr;
    if (!ok && !timedOut) diagnostics.push(linkDiagnostic(link.stderr));
  }
  if (!ok && !diagnostics.some((d) => d.kind === 'error')) {
    const message = timedOut ? `Compiling took longer than ${timeoutMs / 1000} s and was stopped` : 'The compiler failed';
    diagnostics.push({ kind: 'error', file: '', line: 0, column: 0, message, detail: output.trim() });
  }
  return {
    ok, timedOut, program,
    command: `${command} ${['-std=c++20', ...options.shownFlags].join(' ')}`,
    diagnostics: diagnostics.map((d) => ({ ...d, file: clean(d.file), message: clean(d.message), detail: clean(d.detail) })),
    output: clean(output),
    ms: performance.now() - start,
  };
}
