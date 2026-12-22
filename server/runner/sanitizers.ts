import type { SanitizerName, SanitizerReport } from './types.ts';

interface ParsedReport extends SanitizerReport {
  sanitizer: SanitizerName;
}

const START = /(?:ERROR|WARNING): (Address|Leak|Thread)Sanitizer: (.+)$|^(\S+?:\d+(?::\d+)?): runtime error: (.+)$/;

function title(tool: string | undefined, text: string): string {
  if (tool === 'Leak') return 'memory leak';
  const plain = text.replace(/ \(pid=\d+\).*$/, '').replace(/^attempting /, '');
  if (tool === 'Address') return plain.split(' ')[0] ?? plain;
  return plain;
}

/** First position that lies in one of the given project files. */
function firstOwnFrame(text: string, files: string[]): { file: string; line: number } {
  const byName = new Map<string, string>();
  for (const file of files) {
    byName.set(file, file);
    // atos on macOS prints only the base name. Skip ambiguous ones.
    const base = file.split('/').pop()!;
    if (base !== file) byName.set(base, byName.has(base) ? '' : file);
  }
  for (const m of text.matchAll(/([^\s():]+):(\d+)/g)) {
    const file = byName.get(m[1]!.replace(/^\.\//, ''));
    if (file) return { file, line: Number(m[2]) };
  }
  return { file: '', line: 0 };
}

/** Splits one sanitizer log into its reports. */
export function parseSanitizerLog(log: string, files: string[], test: string): ParsedReport[] {
  const reports: { sanitizer: SanitizerName; title: string; lines: string[] }[] = [];
  for (const raw of log.split('\n')) {
    const line = raw.replace(/^==\d+==\s*/, '');
    const m = START.exec(line);
    if (m) {
      reports.push({
        sanitizer: m[3] ? 'ubsan' : m[1] === 'Thread' ? 'tsan' : 'asan',
        title: title(m[1], m[4] ?? m[2]!),
        lines: [line],
      });
    } else if (!/^=+$/.test(line)) {
      reports.at(-1)?.lines.push(line);
    }
  }
  return reports.map((r) => {
    const text = r.lines.join('\n').trimEnd();
    return { sanitizer: r.sanitizer, title: r.title, text, tests: [test], ...firstOwnFrame(text, files) };
  });
}

/** One bug usually shows up in many tests. Report it once. */
export function mergeReports(reports: ParsedReport[]): ParsedReport[] {
  const merged = new Map<string, ParsedReport>();
  for (const report of reports) {
    // Without a position there is no sign that two reports are the same bug.
    const place = report.file ? `${report.file}:${report.line}` : report.text;
    const key = `${report.sanitizer}|${report.title}|${place}`;
    const known = merged.get(key);
    if (!known) merged.set(key, { ...report, tests: [...report.tests] });
    else for (const t of report.tests) if (!known.tests.includes(t)) known.tests.push(t);
  }
  return [...merged.values()];
}
