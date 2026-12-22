import type { Diagnostic } from './types.ts';

const POSITION = /^(.+?):(\d+):(?:(\d+):)? (fatal error|error|warning|note): (.*)$/;
const NOISE = /^(In file included from |\s+from .*[:,]$|\d+ (warning|error)s?( and \d+ errors?)? generated\.|.*: (In|At) .*:$|compilation terminated)/;

/** Reads the text output shared by Clang and GCC. */
export function parseDiagnostics(output: string): Diagnostic[] {
  const found: Diagnostic[] = [];
  let current: Diagnostic | undefined;
  for (const line of output.split('\n')) {
    const match = POSITION.exec(line);
    if (match) {
      const [, path = '', row, column, kind, message = ''] = match;
      const file = path.replace(/^(\.\/)+/, '');
      if (kind === 'note') {
        if (current) current.detail += `${file}:${row}: note: ${message}\n`;
        continue;
      }
      current = {
        kind: kind === 'warning' ? 'warning' : 'error',
        file, line: Number(row), column: Number(column ?? 1), message, detail: '',
      };
      found.push(current);
    } else if (NOISE.test(line)) {
      // A header chain belongs to the next message, not to this one.
      continue;
    } else if (current && line.trim()) {
      current.detail += line + '\n';
    }
  }
  const seen = new Set<string>();
  return found
    .map((d) => ({ ...d, detail: d.detail.trimEnd() }))
    // A header problem is reported once for every file that includes it.
    .filter((d) => {
      const key = `${d.file}:${d.line}:${d.column}:${d.message}`;
      return !seen.has(key) && seen.add(key);
    });
}

/** Linker output has no positions, so it becomes one readable message. */
export function linkDiagnostic(output: string): Diagnostic {
  const names = new Set<string>();
  for (const m of output.matchAll(/undefined reference to [`'"](.+?)['"]$/gm)) names.add(m[1]!);
  for (const m of output.matchAll(/^\s+"(.+)", referenced from:$/gm)) names.add(m[1]!);
  const duplicate = /duplicate symbol|multiple definition/.test(output);
  const message = names.size > 0
    ? `Declared but not defined: ${[...names].join(', ')}`
    : duplicate ? 'The same symbol is defined more than once' : 'Linking failed';
  return { kind: 'error', file: '', line: 0, column: 0, message, detail: output.trim() };
}
