export interface DiffLine {
  sign: '' | '+' | '-';
  /** Line numbers from 1, or null where the line does not exist. */
  before: number | null;
  after: number | null;
}
export type DiffRow = DiffLine | { skipped: number };

/** The same line breaks as Monaco, without empty lines at the end. An empty or missing file has no lines. */
export const toLines = (text: string): string[] => (text.trimEnd() ? text.trimEnd().split(/\r\n|\r|\n/) : []);

/** Above this, the changed part is shown as removed and added as a whole. */
const MAX_CELLS = 9_000_000;

/** The shortest line diff, by longest common subsequence. */
export function diffLines(a: string[], b: string[]): DiffLine[] {
  let start = 0;
  while (start < a.length && start < b.length && a[start] === b[start]) start++;
  let endA = a.length, endB = b.length;
  while (endA > start && endB > start && a[endA - 1] === b[endB - 1]) { endA--; endB--; }

  const n = endA - start, m = endB - start, width = m + 1;
  const small = n * m <= MAX_CELLS;
  // common[i * width + j]: how many lines the rests from i and j have in common.
  const common = new Uint32Array(small ? (n + 1) * width : 0);
  if (small) {
    for (let i = n - 1; i >= 0; i--) {
      for (let j = m - 1; j >= 0; j--) {
        common[i * width + j] = a[start + i] === b[start + j]
          ? common[(i + 1) * width + j + 1]! + 1 : Math.max(common[(i + 1) * width + j]!, common[i * width + j + 1]!);
      }
    }
  }

  const lines: DiffLine[] = [];
  const same = (i: number, j: number): void => { lines.push({ sign: '', before: i + 1, after: j + 1 }); };
  for (let i = 0; i < start; i++) same(i, i);
  let i = 0, j = 0;
  while (i < n || j < m) {
    if (small && i < n && j < m && a[start + i] === b[start + j]) same(start + i++, start + j++);
    else if (i < n && (j >= m || !small || common[(i + 1) * width + j]! >= common[i * width + j + 1]!)) lines.push({ sign: '-', before: start + ++i, after: null });
    else lines.push({ sign: '+', before: null, after: start + ++j });
  }
  for (let k = 0; endA + k < a.length; k++) same(endA + k, endB + k);
  return lines;
}

/** Keeps the changes with a few lines around them. */
export function foldUnchanged(lines: DiffLine[], context = 4): DiffRow[] {
  const keep = new Uint8Array(lines.length);
  lines.forEach((line, i) => { if (line.sign) keep.fill(1, Math.max(0, i - context), i + context + 1); });
  const rows: DiffRow[] = [];
  lines.forEach((line, i) => {
    const last = rows.at(-1);
    if (keep[i]) rows.push(line);
    else if (last && 'skipped' in last) last.skipped++;
    else rows.push({ skipped: 1 });
  });
  return rows;
}
