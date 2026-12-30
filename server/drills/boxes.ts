// When a question comes again. All functions are free of the database and the clock.

/** The days until a question is due again, for the boxes 0 to 5. */
const DAYS = [0, 1, 3, 7, 14, 30];
export const LAST_BOX = DAYS.length - 1;
/** Questions in these boxes are known well. */
export const KNOWN_BOX = 4;
export const SESSION_SIZE = 15;
const DAY_BEGINS = 4;

const two = (n: number): string => String(n).padStart(2, '0');
const toDay = (d: Date): string => `${d.getFullYear()}-${two(d.getMonth() + 1)}-${two(d.getDate())}`;

/** The local day, such as 2026-01-31. It begins at 04:00. */
export function dayOf(time: number): string {
  const d = new Date(time);
  return toDay(new Date(d.getFullYear(), d.getMonth(), d.getDate() - (d.getHours() < DAY_BEGINS ? 1 : 0)));
}

/** Calendar days, so a change to summer time does not matter. */
export function addDays(day: string, days: number): string {
  const [year, month, date] = day.split('-').map(Number) as [number, number, number];
  return toDay(new Date(year, month - 1, date + days));
}

/** `box` is null for a new question. */
export const nextBox = (box: number | null, right: boolean): number => (right ? Math.min((box ?? 0) + 1, LAST_BOX) : 0);

export const dueDay = (box: number, today: string): string => addDays(today, DAYS[box]!);

export interface Boxed { box: number; dueDay: string; answeredAt: string }

/** First the questions that are due, the oldest first, and then new ones. */
export function chooseQuestions<T extends { id: string }>(questions: T[], boxes: ReadonlyMap<string, Boxed>, today: string, size = SESSION_SIZE): T[] {
  const due = questions.filter((q) => (boxes.get(q.id)?.dueDay ?? '~') <= today).sort((a, b) => {
    const [x, y] = [boxes.get(a.id)!, boxes.get(b.id)!];
    return x.dueDay < y.dueDay ? -1 : x.dueDay > y.dueDay ? 1 : x.answeredAt < y.answeredAt ? -1 : x.answeredAt > y.answeredAt ? 1 : 0;
  });
  return [...due, ...questions.filter((q) => !boxes.has(q.id))].slice(0, size);
}
