import { useRef, type KeyboardEvent, type PointerEvent } from 'react';

/** A bar that resizes the panel to its left, or the panel below it. */
export function Splitter({ axis, value, min, max, label, onChange }: {
  axis: 'x' | 'y'; value: number; min: number; max: number; label: string; onChange: (value: number) => void;
}) {
  const drag = useRef<{ start: number; value: number }>(null);
  const set = (v: number): void => onChange(Math.round(Math.max(min, Math.min(max, v))));
  const at = (e: PointerEvent): number => (axis === 'x' ? e.clientX : -e.clientY);
  const key = (e: KeyboardEvent): void => {
    const step = (axis === 'x' ? { ArrowLeft: -20, ArrowRight: 20 } : { ArrowUp: 20, ArrowDown: -20 } as Record<string, number>)[e.key as never];
    if (!step) return;
    e.preventDefault();
    set(value + step);
  };
  return (
    <button
      type="button" className={`splitter ${axis}`} aria-label={label} onKeyDown={key}
      onPointerDown={(e) => { e.currentTarget.setPointerCapture(e.pointerId); drag.current = { start: at(e), value }; }}
      onPointerMove={(e) => { if (drag.current) set(drag.current.value + at(e) - drag.current.start); }}
      onPointerUp={() => { drag.current = null; }} onPointerCancel={() => { drag.current = null; }}
    />
  );
}
