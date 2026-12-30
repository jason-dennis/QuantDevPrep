/** Solves a question of level 1. */
export function solveMaths(text: string): string {
  const [a, sign, b] = text.split(' ') as [string, string, string];
  const [x, y] = [Number(a), Number(b)];
  return String(sign === '+' ? x + y : sign === '−' ? x - y : sign === '×' ? x * y : x / y);
}
