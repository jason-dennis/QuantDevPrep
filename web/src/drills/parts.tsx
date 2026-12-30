// The parts that several drills share.
import { useEffect, useRef, useState, type ReactNode } from 'react';
import { Link, useLocation } from 'wouter';
import { Inline } from '../markdown.tsx';
import { clock } from '../format.ts';
import { Icon, Page, Tabs } from '../ui.tsx';

export type Part = 'quiz' | 'structures' | 'probability' | 'maths';
const PARTS: { id: Part; label: string }[] = [
  { id: 'quiz', label: 'Quiz' }, { id: 'structures', label: 'Choose the structure' }, { id: 'probability', label: 'Probability' }, { id: 'maths', label: 'Mental maths' },
];

/** The frame of a list: the title and the four parts. */
export function DrillsPage({ part, errors = [], children }: { part: Part; errors?: string[]; children: ReactNode }) {
  const [, navigate] = useLocation();
  return (
    <Page section="drills" title="Drills">
      <div className="tabs drill-tabs"><Tabs<Part> items={PARTS} value={part} onChange={(id) => navigate(`/drills/${id}`)} /></div>
      <div className="scroll">
        {errors.map((text) => <p key={text} className="notice error"><Icon name="warn" tone="error" />{text}</p>)}
        <div className="groups drill">{children}</div>
      </div>
    </Page>
  );
}

/** The frame of one exercise, with the way back to its list. */
export function DrillPage({ part, title, note, children }: { part: Part; title: string; note?: ReactNode; children: ReactNode }) {
  return (
    <Page section="drills" title={title} collapsed note={note}
      before={<Link className="button" href={`/drills/${part}`} aria-label={`Back to ${PARTS.find((p) => p.id === part)!.label}`}><Icon name="left" size={14} />Back</Link>}>
      <div className="scroll"><div className="exercise">{children}</div></div>
    </Page>
  );
}

/** Counts down, but stops nothing: afterwards it counts how long it is over. */
export function ShownTime({ minutes }: { minutes: number }) {
  const [start] = useState(Date.now);
  const [now, setNow] = useState(start);
  useEffect(() => {
    const timer = setInterval(() => setNow(Date.now()), 1000);
    return () => clearInterval(timer);
  }, []);
  const left = minutes * 60_000 - (now - start);
  return <span role="timer" className={`clock ${left <= 0 ? 'late' : ''}`}>{left > 0 ? clock(left) : `+${clock(-left)}`}</span>;
}

/** The points of a good answer. The user says which ones they had. */
export function Points({ points, ticks, onChange }: { points: string[]; ticks: boolean[]; onChange?: (ticks: boolean[]) => void }) {
  return (
    <div className="points">
      {points.map((point, i) => (
        <label key={i} className={ticks[i] ? 'on' : ''}>
          <input type="checkbox" checked={ticks[i] ?? false} disabled={!onChange} onChange={(e) => onChange?.(points.map((_, j) => (j === i ? e.target.checked : ticks[j] ?? false)))} />
          <span><Inline text={point} /></span>
        </label>
      ))}
    </div>
  );
}

/** Calls the newest `onKey` for every key, and never for a key that is held down. */
export function useKeys(onKey: (e: KeyboardEvent) => void): void {
  const latest = useRef(onKey);
  useEffect(() => { latest.current = onKey; });
  useEffect(() => {
    const key = (e: KeyboardEvent): void => { if (!e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey) latest.current(e); };
    window.addEventListener('keydown', key);
    return () => window.removeEventListener('keydown', key);
  }, []);
}
