const MONTHS = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];

/** "21 Dec", with the year if it is not this year. */
export function shortDate(iso: string, now = new Date()): string {
  const d = new Date(iso);
  const day = `${d.getDate()} ${MONTHS[d.getMonth()]}`;
  return d.getFullYear() === now.getFullYear() ? day : `${day} ${d.getFullYear()}`;
}

/** "21 Dec 21:14" */
export function dateTime(iso: string, now?: Date): string {
  const d = new Date(iso);
  const two = (n: number): string => String(n).padStart(2, '0');
  return `${shortDate(iso, now)} ${two(d.getHours())}:${two(d.getMinutes())}`;
}

export const count = (n: number, one: string, many = `${one}s`): string => `${n} ${n === 1 ? one : many}`;

/** 6.2, 96, 1,840 */
export const nanoseconds = (ns: number): string => (ns < 9.95 ? ns.toFixed(1) : Math.round(ns).toLocaleString('en'));

/** 96 ns, 1.3 ns, 12.4 µs */
export function latency(ns: number): string {
  const [value, unit] = ns < 10_000 ? [ns, 'ns'] : ns < 10_000_000 ? [ns / 1000, 'µs'] : [ns / 1e6, 'ms'];
  return `${value < 10 ? value.toFixed(1) : Math.round(value).toLocaleString('en')} ${unit}`;
}

/** 7.9 M ops/s */
export function throughput(ops: number): string {
  const [value, unit] = ops >= 1e6 ? [ops / 1e6, 'M '] : ops >= 1e3 ? [ops / 1e3, 'k '] : [ops, ''];
  return `${value.toLocaleString('en', { minimumFractionDigits: 1, maximumFractionDigits: 1 })} ${unit}ops/s`;
}
