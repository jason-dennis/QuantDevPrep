import { useRef, useState, type KeyboardEvent, type PointerEvent } from 'react';
import type { Diagram, DiagramClass, DiagramLine, Notes } from '../../../server/api-types.ts';

const WIDTH = 176;
const HEAD = 27;
const rows = (text: string): number => text.split('\n').length;
const heightOf = (c: DiagramClass): number => HEAD + Math.max(27, rows(c.fields) * 18 + 9) + Math.max(26, rows(c.methods) * 18 + 8);

type Point = [number, number];

/** Where the line from the middle of `a` to the middle of `b` leaves `a`. */
function edge(a: DiagramClass, b: DiagramClass): Point {
  const cx = a.x + WIDTH / 2, cy = a.y + heightOf(a) / 2;
  const dx = b.x + WIDTH / 2 - cx, dy = b.y + heightOf(b) / 2 - cy;
  const t = Math.min(dx ? WIDTH / 2 / Math.abs(dx) : 9, dy ? heightOf(a) / 2 / Math.abs(dy) : 9);
  return [cx + dx * t, cy + dy * t];
}

function Line({ line, classes }: { line: DiagramLine; classes: DiagramClass[] }) {
  const a = classes.find((c) => c.id === line.from), b = classes.find((c) => c.id === line.to);
  if (!a || !b) return null;
  const p = edge(a, b), q = edge(b, a);
  const length = Math.hypot(q[0] - p[0], q[1] - p[1]) || 1;
  const u: Point = [(q[0] - p[0]) / length, (q[1] - p[1]) / length];
  /** A point `along` the line from `o`, and `side`ways from it. */
  const at = (o: Point, along: number, side: number): string =>
    `${(o[0] + u[0] * along - u[1] * side).toFixed(1)} ${(o[1] + u[1] * along + u[0] * side).toFixed(1)}`;
  return line.kind === 'composition' ? (
    <g><path d={`M${at(p, 14, 0)}L${at(q, 0, 0)}`} /><path d={`M${at(p, 0, 0)}L${at(p, 7, 5)}L${at(p, 14, 0)}L${at(p, 7, -5)}Z`} fill="currentColor" /></g>
  ) : (
    <g><path d={`M${at(p, 0, 0)}L${at(q, -12, 0)}`} /><path d={`M${at(q, 0, 0)}L${at(q, -12, 7)}L${at(q, -12, -7)}Z`} className="arrow" /></g>
  );
}

export function NotesTab({ notes, onChange }: { notes: Notes; onChange: (change: Notes) => void }) {
  const { classes, lines } = notes.diagram;
  const [selected, setSelected] = useState<number | null>(null);
  const [tool, setTool] = useState<DiagramLine['kind'] | null>(null);
  const [from, setFrom] = useState<number | null>(null);
  const drag = useRef<{ id: number; dx: number; dy: number }>(null);
  const current = classes.find((c) => c.id === selected);

  const setDiagram = (change: Partial<Diagram>): void => onChange({ ...notes, diagram: { ...notes.diagram, ...change } });
  const patch = (id: number, change: Partial<DiagramClass>): void =>
    setDiagram({ classes: classes.map((c) => (c.id === id ? { ...c, ...change } : c)) });
  const add = (): void => {
    const id = Math.max(0, ...classes.map((c) => c.id)) + 1;
    // Not exactly on top of the class that was added before.
    const shift = (classes.length % 6) * 16;
    setDiagram({ classes: [...classes, { id, x: 120 + shift, y: 130 + shift, name: 'NewClass', fields: '', methods: '' }] });
    setSelected(id);
  };
  const remove = (id: number): void => {
    setDiagram({ classes: classes.filter((c) => c.id !== id), lines: lines.filter((l) => l.from !== id && l.to !== id) });
    setSelected(null);
    if (from === id) setFrom(null);
  };
  const pickTool = (kind: DiagramLine['kind']): void => { setTool(tool === kind ? null : kind); setFrom(null); };
  /** Selects a class, or connects it if a line is being drawn. */
  const pick = (id: number): void => {
    if (!tool) return setSelected(id);
    if (from === null) return setFrom(id);
    if (from === id) return;
    if (!lines.some((l) => l.from === from && l.to === id && l.kind === tool)) setDiagram({ lines: [...lines, { from, to: id, kind: tool }] });
    setFrom(null);
    setTool(null);
  };
  const down = (e: PointerEvent, c: DiagramClass): void => {
    pick(c.id);
    if (tool) return;
    e.currentTarget.setPointerCapture(e.pointerId);
    drag.current = { id: c.id, dx: e.clientX - c.x, dy: e.clientY - c.y };
  };
  const move = (e: PointerEvent, c: DiagramClass): void => {
    if (drag.current?.id !== c.id) return;
    const x = Math.max(0, Math.min(460, e.clientX - drag.current.dx)), y = Math.max(0, Math.min(340, e.clientY - drag.current.dy));
    if (x !== c.x || y !== c.y) patch(c.id, { x, y });
  };
  const key = (e: KeyboardEvent, id: number): void => {
    if (e.key === 'Enter' || e.key === ' ') pick(id);
    else if (e.key === 'Delete' || e.key === 'Backspace') remove(id);
    else return;
    e.preventDefault();
  };
  const tip = !tool ? '' : tool === 'inheritance'
    ? from === null ? 'Select the derived class.' : 'Now select the base class.'
    : from === null ? 'Select the class that owns the part.' : 'Now select the part.';

  return (
    <div className="notes">
      <label className="field">
        <span className="label">Notes</span>
        <textarea className="notes-text" value={notes.text} onChange={(e) => onChange({ ...notes, text: e.target.value })} />
      </label>
      <div className="diagram-tools">
        <span className="label">Class diagram</span>
        <button type="button" onClick={add}>Add class</button>
        <button type="button" aria-pressed={tool === 'inheritance'} onClick={() => pickTool('inheritance')}>Inheritance</button>
        <button type="button" aria-pressed={tool === 'composition'} onClick={() => pickTool('composition')}>Composition</button>
      </div>
      {tip && <div className="accent">{tip}</div>}
      <div className="diagram">
        <svg role="img" aria-label="Lines between classes" width="10" height="10" viewBox="0 0 10 10">
          {lines.map((line, i) => <Line key={i} line={line} classes={classes} />)}
        </svg>
        {classes.map((c) => (
          <button
            key={c.id} type="button" aria-label={c.name || 'Class without a name'} className={`diagram-class ${c.id === selected || c.id === from ? 'on' : ''}`}
            style={{ left: c.x, top: c.y, height: heightOf(c) }}
            onPointerDown={(e) => down(e, c)} onPointerMove={(e) => move(e, c)} onPointerUp={() => { drag.current = null; }}
            onPointerCancel={() => { drag.current = null; }} onKeyDown={(e) => key(e, c.id)}
          >
            <span>{c.name}</span><span>{c.fields}</span><span>{c.methods}</span>
          </button>
        ))}
      </div>
      {current && (
        <div className="diagram-fields">
          <label><span className="label">Class name</span><input className="input mono" maxLength={200} value={current.name} onChange={(e) => patch(current.id, { name: e.target.value })} /></label>
          <label><span className="label">Fields</span><textarea maxLength={5000} value={current.fields} onChange={(e) => patch(current.id, { fields: e.target.value })} /></label>
          <label><span className="label">Methods</span><textarea maxLength={5000} value={current.methods} onChange={(e) => patch(current.id, { methods: e.target.value })} /></label>
        </div>
      )}
    </div>
  );
}
