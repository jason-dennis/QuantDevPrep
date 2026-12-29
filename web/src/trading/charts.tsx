// Small charts without a library.
import { useState, type PointerEvent } from 'react';
import { amount, points as formatPoints } from '../format.ts';

/** Above this, the bar is full. The number next to it is always exact. */
const MOST = 200;

/** The points on a scale from 0 to 100. With more points, the scale grows and the mark of the reference moves to the left. */
export function PointsBar({ points }: { points: number }) {
  const end = Math.min(MOST, Math.max(100, points));
  const reference = 10_000 / end;
  return (
    <div className="points-bar" role="img" aria-label={`${formatPoints(points)} points. The simple strategy has 0 and the reference 100.`}>
      <div className="points-track">
        <span className="points-fill" style={{ width: `${Math.min(points, 100) / end * 100}%` }} />
        {points > 100 && <span className="points-extra" style={{ left: `${reference}%` }} />}
        <span className="points-mark" style={{ left: 0 }} />
        <span className="points-mark" style={{ left: `${reference}%` }} />
      </div>
      <div className="points-labels">
        <span>0 Simple strategy</span>
        {/* Moves with its mark, but never over the right end. */}
        <span style={{ left: `${reference}%`, transform: `translateX(-${reference}%)` }}>100 Reference</span>
      </div>
    </div>
  );
}

/** One line with a zero line, and the smallest and largest value. Values can be missing. */
export function LineChart({ values, label, format = (n) => amount(n), describe, dots = false }: {
  values: (number | null)[]; label: string; format?: (n: number) => string;
  /** What the pointer is on, for example "Run 3". */
  describe?: (index: number) => string; dots?: boolean;
}) {
  const [at, setAt] = useState<number | null>(null);
  const real = values.filter((v) => v !== null);
  if (real.length === 0) return <p className="muted">There is nothing to draw.</p>;
  // Not Math.min(...real): a long day would have too many arguments.
  const smallest = real.reduce((a, b) => Math.min(a, b)), largest = real.reduce((a, b) => Math.max(a, b));
  const low = Math.min(0, smallest);
  const height = Math.max(0, largest) - low || 1;
  const x = (i: number): number => (values.length === 1 ? 50 : (i / (values.length - 1)) * 100);
  const y = (v: number): number => 100 - ((v - low) / height) * 100;
  let pen = false;
  const path = values.map((v, i) => {
    const command = v === null ? '' : `${pen ? 'L' : 'M'}${x(i).toFixed(2)} ${y(v).toFixed(2)}`;
    pen = v !== null;
    return command;
  }).join('');
  /** The text of a label needs about a seventh of the height. */
  const far = (a: number, b: number): boolean => Math.abs(y(a) - y(b)) > 14;
  const labels = [largest, ...(far(smallest, largest) ? [smallest] : [])];
  if (labels.every((v) => far(v, 0))) labels.push(0);
  const move = (e: PointerEvent<HTMLDivElement>): void => {
    const box = e.currentTarget.getBoundingClientRect();
    setAt(Math.round(Math.max(0, Math.min(1, (e.clientX - box.left) / box.width)) * (values.length - 1)));
  };
  const shown = at === null ? undefined : values[at];
  const where = (i: number): string => describe?.(i) ?? `${Math.round(x(i))} % of the day`;
  return (
    <figure className="chart">
      <figcaption>
        <span>{label}</span>
        <span className="mono">{at !== null && shown !== undefined ? `${where(at)}: ${shown === null ? 'no number' : format(shown)}` : ''}</span>
      </figcaption>
      <div className="chart-body" role="img" aria-label={`${label}. Smallest value ${format(smallest)}, largest value ${format(largest)}.`}>
        <div className="chart-labels" aria-hidden="true">{labels.map((v) => <span key={v} style={{ top: `${y(v)}%` }}>{format(v)}</span>)}</div>
        <div className="chart-plot" onPointerMove={move} onPointerLeave={() => setAt(null)}>
          <svg viewBox="0 0 100 100" preserveAspectRatio="none" aria-hidden="true">
            <line className="chart-zero" x1="0" x2="100" y1={y(0)} y2={y(0)} />
            {at !== null && <line className="chart-cross" x1={x(at)} x2={x(at)} y1="0" y2="100" />}
            <path className="chart-line" d={path} />
          </svg>
          {values.map((v, i) => (v !== null && (dots || i === at)
            ? <span key={i} className="chart-dot" style={{ left: `${x(i)}%`, top: `${y(v)}%` }} /> : null))}
        </div>
      </div>
    </figure>
  );
}
