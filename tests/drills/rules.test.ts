import { describe, expect, test } from 'vitest';
import { isRightNumber, isSameText, parseAnswer } from '../../server/drills/answers.ts';
import { addDays, chooseQuestions, dayOf, dueDay, nextBox, type Boxed } from '../../server/drills/boxes.ts';
import { createQuestion, KINDS, LEVELS, type Level } from '../../server/drills/maths.ts';

describe('answers', () => {
  test.each([
    ['12', 12], ['-0.5', -0.5], ['.5', 0.5], ['-.5', -0.5], ['5.', 5], ['+3', 3], ['0', 0], ['-0', 0], ['007', 7],
    ['0,375', 0.375], [',5', 0.5], ['37.5%', 0.375], ['37,5 %', 0.375], ['-5%', -0.05], ['100%', 1],
    ['3/8', 0.375], ['6/16', 0.375], [' 3 / 8 ', 0.375], ['-1/2', -0.5], ['0/5', 0], ['1.5/3', 0.5], ['\u22122', -2], ['- 2', -2], ['\t4\n', 4],
  ])('%j is a number', (text, value) => expect(parseAnswer(text)).toBeCloseTo(value, 12));

  test.each(['', ' ', '1/0', '0/0', '1/0.0', 'abc', '1e3', 'Infinity', 'NaN', '0x10', '1 2', '1.2.3', '1,2,3', '1.000,5', '/2', '1/', '1/2/3', '1/-2', '50%%', '%', '3/8%', '-', '.', ',', '--1', '5 apples', '1 1/2'])(
    '%j is no number', (text) => {
      expect(parseAnswer(text)).toBeNull();
      expect(isRightNumber(text, 1, 100)).toBeNull();
    });

  test('all ways to write 3/8 are right', () => {
    for (const text of ['37.5%', '0.375', '0,375', '6/16', '3/8', '.375', ' 0.3750 ']) expect(isRightNumber(text, 3 / 8, 0.0006)).toBe(true);
    for (const text of ['37.5', '0.38', '8/3', '-3/8']) expect(isRightNumber(text, 3 / 8, 0.0006)).toBe(false);
  });

  test('the tolerance includes its limit, and 0 still allows rounding', () => {
    expect(isRightNumber('0.3', 0.2, 0.1)).toBe(true);
    expect(isRightNumber('0.30001', 0.2, 0.1)).toBe(false);
    expect(isRightNumber('0.3', 0.1 + 0.2)).toBe(true);
    expect(isRightNumber('1/3', 1 / 3)).toBe(true);
    expect(isRightNumber('0.333', 1 / 3)).toBe(false);
    expect(isRightNumber('0.00000001', 0)).toBe(false);
  });

  test('a comma can separate thousands if that is right', () => {
    expect(isRightNumber('10,094', 10094)).toBe(true);
    expect(isRightNumber('1,234,567', 1234567)).toBe(true);
    expect(isRightNumber('1,375', 1.375)).toBe(true);
    expect(isRightNumber('0,375', 375)).toBe(false);
  });

  test('a percent sign can be the unit of the question', () => {
    expect(isRightNumber('25 %', 25)).toBe(false);
    expect(isRightNumber('25 %', 25, 0, { percentIsUnit: true })).toBe(true);
    expect(isRightNumber('25 %', 0.25, 0, { percentIsUnit: true })).toBe(true);
  });

  test('printed texts are compared without spaces', () => {
    expect(isSameText(' [1,2] ', '[1, 2]')).toBe(true);
    expect(isSameText('1\n16 16', '1 16 16')).toBe(true);
    expect(isSameText('false 2', 'False 2')).toBe(false);
  });
});

describe('boxes', () => {
  const at = (...parts: [number, number, number, number, number]) => new Date(...parts).getTime();

  test('a right answer moves one box up, and a wrong one to box 0', () => {
    expect([null, 0, 1, 2, 3, 4, 5].map((box) => nextBox(box, true))).toEqual([1, 1, 2, 3, 4, 5, 5]);
    expect([null, 0, 3, 5].map((box) => nextBox(box, false))).toEqual([0, 0, 0, 0]);
  });

  test('each box has its number of days', () => {
    expect([0, 1, 2, 3, 4, 5].map((box) => dueDay(box, '2026-01-30'))).toEqual(['2026-01-30', '2026-01-31', '2026-02-02', '2026-02-06', '2026-02-13', '2026-03-01']);
  });

  test('the day begins at 04:00 local time', () => {
    expect(dayOf(at(2026, 0, 1, 3, 59))).toBe('2025-12-31');
    expect(dayOf(at(2026, 0, 1, 4, 0))).toBe('2026-01-01');
    expect(dayOf(at(2026, 0, 1, 23, 59))).toBe('2026-01-01');
  });

  test('a change to summer time does not move the day', () => {
    expect(addDays('2026-03-28', 1)).toBe('2026-03-29');
    expect(addDays('2026-03-28', 3)).toBe('2026-03-31');
    expect(addDays('2026-10-24', 3)).toBe('2026-10-27');
    expect(addDays('2028-02-28', 1)).toBe('2028-02-29');
  });

  test('a session begins with the oldest due questions, and then come new ones', () => {
    const questions = ['new-1', 'late', 'today', 'tomorrow', 'oldest', 'new-2'].map((id) => ({ id }));
    const box = (due: string, answeredAt = ''): Boxed => ({ box: 1, dueDay: due, answeredAt });
    const boxes = new Map([['late', box('2026-01-02', 'b')], ['today', box('2026-01-05')], ['tomorrow', box('2026-01-06')], ['oldest', box('2026-01-02', 'a')]]);
    expect(chooseQuestions(questions, boxes, '2026-01-05').map((q) => q.id)).toEqual(['oldest', 'late', 'today', 'new-1', 'new-2']);
    expect(chooseQuestions(questions, boxes, '2026-01-05', 2).map((q) => q.id)).toEqual(['oldest', 'late']);
    expect(chooseQuestions(Array.from({ length: 40 }, (_, i) => ({ id: String(i) })), new Map(), '2026-01-05')).toHaveLength(15);
  });
});

describe('mental maths', () => {
  /** Always the same numbers, so a failure can be repeated. */
  const random = (seed: number) => () => {
    seed = (seed * 48271) % 2147483647;
    return seed / 2147483647;
  };
  const number = (text: string): number => { const [a, b = '1'] = text.split('/'); return Number(a) / Number(b); };
  const solve = (text: string): number => {
    const [a, sign, b] = text.includes(' % of ') ? [text.split(' ')[0]!, '%', text.split(' ')[3]!] : text.split(' ') as [string, string, string];
    const [x, y] = [number(a), number(b)];
    return sign === '+' ? x + y : sign === '−' ? x - y : sign === '×' ? x * y : sign === '÷' ? x / y : (x * y) / 100;
  };

  test.each(LEVELS)('level %i has right answers inside its limits', (level) => {
    const next = random(level);
    let last: string | null = null;
    for (let i = 0; i < 20_000; i++) {
      const { text, answer } = createQuestion(level, last, next);
      expect(text).not.toBe(last);
      last = text;
      const value = parseAnswer(answer)!;
      if (Math.abs(value - solve(text)) > 1e-9) throw new Error(`${text} is not ${answer}`);
      const numbers = text.match(/[\d.]+/g)!.map(Number);
      const most = level === 1 ? 200 : level === 2 ? 1000 : 100_000;
      if (Math.max(value, ...numbers) > most || value < 0) throw new Error(`${text} = ${answer} is outside of level ${level}`);
      if (level < 3 && text.includes('.') && Math.max(value, ...numbers) > 20) throw new Error(`${text} is larger than 20`);
      if (level === 1 && text.includes('.')) throw new Error(`${text} has decimals`);
      if (!answer.includes('/') && (answer.split('.')[1] ?? '').length > 2) throw new Error(`${text} = ${answer} has too many decimals`);
      for (const [, bottom] of text.matchAll(/\/(\d+)/g)) if (Number(bottom) > 12) throw new Error(text);
    }
  });

  test('all kinds of a level are equally likely', () => {
    for (const [level, kinds] of [[1, ['+', '−', '×', '÷']], [3, ['×', '/', '%']]] as [Level, string[]][]) {
      const next = random(7);
      const found = new Map<string, number>();
      for (let i = 0; i < 8000; i++) {
        const { text } = createQuestion(level, null, next);
        const kind = [...kinds].reverse().find((k) => text.includes(k))!;
        found.set(kind, (found.get(kind) ?? 0) + 1);
      }
      // Level 3 has two kinds of products.
      const shares = kinds.map((k) => found.get(k)! / 8000 * KINDS[level].length);
      expect(shares.map(Math.round)).toEqual(level === 1 ? [1, 1, 1, 1] : [2, 1, 1]);
    }
  });
});
