import { useEffect, useRef } from 'react';
import { Link, useLocation } from 'wouter';
import { clock } from '../format.ts';
import { refreshRunning, useRemaining, useRunning } from './running.ts';

const LATE = 5 * 60_000;

/** The time that is left. In the last 5 minutes, or in the last `late` milliseconds, it has another colour. */
export function Clock({ endsAt, onEnd, late = LATE }: { endsAt: number; onEnd: () => void; late?: number }) {
  const left = useRemaining(endsAt);
  const over = left === 0;
  const end = useRef(onEnd);
  useEffect(() => { end.current = onEnd; });
  useEffect(() => {
    if (!over) return;
    // A moment later, so that it is surely over on the server too.
    const timer = setTimeout(() => end.current(), 300);
    return () => clearTimeout(timer);
  }, [over]);
  return <span role="timer" aria-label="Time left" className={`clock ${left <= late ? 'late' : ''}`}>{clock(left)}</span>;
}

/** Above every page while an interview is running. Its own page has a clock already. */
export function RunningBar() {
  const running = useRunning();
  const [path] = useLocation();
  useEffect(() => { void refreshRunning(); }, [path]);
  if (!running || path === `/interview/${running.number}`) return null;
  return (
    <aside aria-label="Running interview" className="running-bar">
      <span>Interview {running.number} is running.</span>
      <Clock key={running.endsAt} endsAt={running.endsAt} onEnd={() => void refreshRunning()} />
      <Link href={`/interview/${running.number}`}>Go back to it</Link>
    </aside>
  );
}
