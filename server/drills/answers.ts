// Compares what the user typed with the right answer.

/** For the calculation, also if the tolerance is 0. */
const ROUNDING = 1e-9;

/**
 * Reads 12, -0.5, .5, 0,375, 37.5% and 6/16. A comma is a decimal point.
 * Everything else is null: an empty text, words, and a division by 0.
 */
export function parseAnswer(text: string): number | null {
  const clean = text.trim().replace(/\u2212/g, '-').replace(/\s*([/%])\s*/g, '$1').replace(/^([+-])\s+/, '$1').replaceAll(',', '.');
  const found = /^([+-]?)(\d+\.?\d*|\.\d+)(?:\/(\d+\.?\d*|\.\d+)|(%))?$/.exec(clean);
  if (!found) return null;
  const [, sign, top, bottom, percent] = found;
  const value = Number(top) / (bottom !== undefined ? Number(bottom) : percent ? 100 : 1);
  if (!Number.isFinite(value)) return null;
  return sign === '-' && value !== 0 ? -value : value;
}

/** null if the text is no number. */
export function isRightNumber(text: string, answer: number, tolerance = 0, { percentIsUnit = false } = {}): boolean | null {
  const value = parseAnswer(text);
  // 10,094 is a thousands separator to many people. It only counts if that is the right number.
  const thousands = /^[+-]?[1-9]\d{0,2}(,\d{3})+$/.test(text.trim()) ? Number(text.trim().replaceAll(',', '')) : null;
  if (value === null && thousands === null) return null;
  const readings = [value, thousands];
  // Some questions ask "how many percent", so 5% is the answer 5.
  if (percentIsUnit && value !== null && text.trim().endsWith('%')) readings.push(value * 100);
  return readings.some((v) => v !== null && Math.abs(v - answer) <= tolerance + ROUNDING);
}

/** What a program prints, compared without spaces. */
export const isSameText = (text: string, answer: string): boolean => text.replace(/\s/g, '') === answer.replace(/\s/g, '');
