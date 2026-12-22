import { expect, test } from 'vitest';
import { diffLines, foldUnchanged, toLines } from '../../web/src/diff.ts';

const show = (a: string, b: string): string[] => {
  const [old, now] = [toLines(a), toLines(b)];
  return diffLines(old, now).map((l) => `${l.sign || ' '}${l.after === null ? old[l.before! - 1] : now[l.after - 1]}`);
};

test('shows changed, added and removed lines', () => {
  expect(show('a\nb\nc\n', 'a\nX\nc\nd\n')).toEqual([' a', '-b', '+X', ' c', '+d']);
  expect(show('a\nb\nc\nd', 'b\nd')).toEqual(['-a', ' b', '-c', ' d']);
  expect(show('a\r\nb', 'a\nb\n\n')).toEqual([' a', ' b']);
  expect(show('', 'a')).toEqual(['+a']);
  expect(show('a', '')).toEqual(['-a']);
  expect(show('a\na', 'a')).toEqual([' a', '-a']);
});

test('numbers the lines of both versions', () => {
  expect(diffLines(['a', 'b', 'c'], ['b', 'x', 'c'])).toEqual([
    { sign: '-', before: 1, after: null }, { sign: '', before: 2, after: 1 }, { sign: '+', before: null, after: 2 }, { sign: '', before: 3, after: 3 },
  ]);
});

test('every diff turns the old text into the new one, with as few changes as possible', () => {
  let seed = 7;
  const random = (n: number): number => (seed = (seed * 48271) % 2147483647) % n;
  const text = (): string[] => Array.from({ length: random(9) }, () => 'abc'[random(3)]!);
  /** The number of common lines, the slow and obvious way. */
  const common = (a: string[], b: string[]): number => (a.length === 0 || b.length === 0 ? 0
    : a[0] === b[0] ? 1 + common(a.slice(1), b.slice(1)) : Math.max(common(a.slice(1), b), common(a, b.slice(1))));
  for (let i = 0; i < 300; i++) {
    const [a, b] = [text(), text()];
    const lines = diffLines(a, b);
    expect(lines.filter((l) => l.before !== null).map((l) => a[l.before! - 1])).toEqual(a);
    expect(lines.filter((l) => l.after !== null).map((l) => b[l.after! - 1])).toEqual(b);
    const same = lines.filter((l) => !l.sign);
    expect(same.every((l) => a[l.before! - 1] === b[l.after! - 1])).toBe(true);
    expect(same.length).toBe(common(a, b));
  }
});

test('very different large files stay fast', () => {
  const lines = (prefix: string): string[] => ['same', ...Array.from({ length: 20_000 }, (_, i) => prefix + i), 'end'];
  const result = diffLines(lines('a'), lines('b'));
  expect([result.length, result.filter((l) => !l.sign).length]).toEqual([40_002, 2]);
});

test('folds what is far from a change', () => {
  const before = Array.from({ length: 20 }, (_, i) => `line ${i}`);
  const after = before.with(10, 'new');
  const rows = foldUnchanged(diffLines(before, after));
  expect(rows[0]).toEqual({ skipped: 6 });
  expect(rows.at(-1)).toEqual({ skipped: 5 });
  expect(rows).toHaveLength(12);
  expect(foldUnchanged(diffLines(before, before))).toEqual([{ skipped: 20 }]);
});
