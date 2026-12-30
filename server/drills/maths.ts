// Creates the questions of mental maths. docs/drills.md describes the levels.

export interface MathsQuestion { text: string; answer: string }
export type Random = () => number;
export const LEVELS = [1, 2, 3] as const;
export type Level = (typeof LEVELS)[number];
export const DURATIONS = [2, 5, 8] as const;

type Kind = (random: Random) => MathsQuestion;

const whole = (random: Random, least: number, most: number): number => least + Math.floor(random() * (most - least + 1));
/** 1234 with 2 decimals is 12.34. Whole numbers keep the calculation exact. */
const decimal = (n: number, decimals: number): string => String(Number((n / 10 ** decimals).toFixed(decimals)));
const gcd = (a: number, b: number): number => (b === 0 ? a : gcd(b, a % b));

const sum = (most: number): Kind => (random) => {
  const total = whole(random, 4, most);
  const a = whole(random, 2, total - 2);
  return { text: `${a} + ${total - a}`, answer: String(total) };
};
const difference = (most: number): Kind => (random) => {
  const a = whole(random, 4, most);
  const b = whole(random, 2, a - 2);
  return { text: `${a} − ${b}`, answer: String(a - b) };
};
const product = (a: [number, number], b: [number, number]): Kind => (random) => {
  const [x, y] = [whole(random, ...a), whole(random, ...b)];
  return { text: `${x} × ${y}`, answer: String(x * y) };
};
const division = (a: [number, number], b: [number, number]): Kind => (random) => {
  const [x, y] = [whole(random, ...a), whole(random, ...b)];
  return { text: `${x * y} ÷ ${y}`, answer: String(x) };
};
/** Up to 20, with one or two decimals. */
const decimals = (minus: boolean): Kind => (random) => {
  const places = whole(random, 1, 2);
  const unit = 10 ** places;
  // The last digit is never 0, so both numbers really have this many decimals.
  const part = (most: number): number => { const n = whole(random, 1, most - 1); return n % 10 === 0 ? n + 1 : n; };
  const large = part(20 * unit);
  if (minus) {
    const small = part(Math.max(large, 2));
    const [a, b] = large >= small ? [large, small] : [small, large];
    return { text: `${decimal(a, places)} − ${decimal(b, places)}`, answer: decimal(a - b, places) };
  }
  const other = part(Math.max(20 * unit - large, 2));
  return { text: `${decimal(large, places)} + ${decimal(other, places)}`, answer: decimal(large + other, places) };
};
const fractions: Kind = (random) => {
  const one = (): [number, number] => {
    for (;;) {
      const bottom = whole(random, 2, 12), top = whole(random, 1, bottom - 1);
      if (gcd(top, bottom) === 1) return [top, bottom];
    }
  };
  const [a, b] = one(), [c, d] = one();
  const top = a * d + c * b, bottom = b * d, common = gcd(top, bottom);
  return { text: `${a}/${b} + ${c}/${d}`, answer: bottom === common ? String(top / common) : `${top / common}/${bottom / common}` };
};
const percentage: Kind = (random) => {
  const [percent, of] = [whole(random, 1, 99), whole(random, 10, 999)];
  return { text: `${percent} % of ${of}`, answer: decimal(percent * of, 2) };
};
const decimalProduct: Kind = (random) => {
  const tenths = whole(random, 1, 9) * 10 + whole(random, 1, 9);
  const other = whole(random, 2, 99);
  return { text: `${decimal(tenths, 1)} × ${other}`, answer: decimal(tenths * other, 1) };
};

/** All kinds of a level are equally likely. */
export const KINDS: Record<Level, Kind[]> = {
  1: [sum(200), difference(200), product([2, 12], [2, 12]), division([2, 12], [2, 12])],
  2: [sum(1000), difference(1000), product([10, 99], [2, 9]), division([10, 99], [2, 9]), decimals(false), decimals(true)],
  3: [product([10, 99], [10, 99]), fractions, percentage, decimalProduct],
};

/** The same question does not come twice in a row. */
export function createQuestion(level: Level, last: string | null, random: Random = Math.random): MathsQuestion {
  for (;;) {
    const kinds = KINDS[level];
    const question = kinds[Math.floor(random() * kinds.length)]!(random);
    if (question.text !== last) return question;
  }
}
