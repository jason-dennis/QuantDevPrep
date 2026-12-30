// The interview that is running now. Every page shows it.
import { useEffect, useState, useSyncExternalStore } from 'react';
import type { RunningInterview } from '../../../server/api-types.ts';
import { api } from '../api.ts';

/** `endsAt` is a time of this computer, like Date.now(). */
export interface Running { number: number; endsAt: number }

const listeners = new Set<() => void>();
let running: Running | null = null;

export function setRunning(next: RunningInterview | null): void {
  // Asking again gives a slightly different time. Small differences would only make the clock jump.
  const endsAt = next ? Date.now() + next.remainingMs : 0;
  if (next === null ? running === null : running?.number === next.number && Math.abs(running.endsAt - endsAt) < 1500) return;
  running = next && { number: next.number, endsAt };
  for (const listener of listeners) listener();
}

export const refreshRunning = (): Promise<void> =>
  api<{ running: RunningInterview | null }>('/interviews/running').then((answer) => setRunning(answer.running), () => undefined);

export const useRunning = (): Running | null => useSyncExternalStore((listener) => {
  listeners.add(listener);
  return () => { listeners.delete(listener); };
}, () => running);

/** The milliseconds until `endsAt`, updated every second and exactly at the end. */
export function useRemaining(endsAt: number): number {
  const [now, setNow] = useState(Date.now);
  useEffect(() => {
    const left = endsAt - Date.now();
    if (left <= 0) return;
    const timer = setTimeout(() => setNow(Date.now()), Math.min(left, left % 1000 || 1000) + 5);
    return () => clearTimeout(timer);
  }, [endsAt, now]);
  return Math.max(0, endsAt - now);
}
