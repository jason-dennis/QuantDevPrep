import { useEffect, useRef, useState, type MouseEvent } from 'react';
import type { MathsReply, MathsResult, MathsRun } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { dateTime, points } from '../format.ts';
import { Clock } from '../interviews/Clock.tsx';
import { LineChart } from '../trading/charts.tsx';
import { DrillPage, DrillsPage } from './parts.tsx';

const LEVELS = [
  [1, 'Sums, products and divisions with small numbers'], [2, 'Larger numbers, and decimals'], [3, 'Two digits times two digits, fractions and percentages'],
] as const;
const MINUTES = [2, 5, 8];
type Running = Extract<MathsReply, { state: 'running' }>;

function History({ level, minutes }: { level: number; minutes: number }) {
  const { data } = useApi<{ runs: MathsRun[] }>(`/drills/maths/history?level=${level}&minutes=${minutes}`);
  if (!data) return null;
  const { runs } = data;
  if (runs.length === 0) return <p className="muted">No complete run with level {level} and {minutes} minutes yet.</p>;
  return <LineChart label={`Points of your last runs, level ${level}, ${minutes} minutes`} values={runs.map((r) => r.points)} format={points} describe={(i) => dateTime(runs[i]!.date)} dots />;
}

function Game({ first, onDone }: { first: Running; onDone: (result: MathsResult) => void }) {
  const [run, setRun] = useState(first);
  const [endsAt] = useState(() => Date.now() + first.remainingMs);
  const [text, setText] = useState('');
  const [error, setError] = useState('');
  const input = useRef<HTMLInputElement>(null);
  const busy = useRef(false);
  const receive = (r: MathsReply): void => {
    setError('');
    setText('');
    if (r.state === 'done') onDone(r.result);
    else setRun(r);
  };
  const call = (request: Promise<MathsReply>): void => {
    busy.current = true;
    request.then(receive, (e: Error) => setError(e.message)).finally(() => { busy.current = false; });
  };
  const answer = (): void => { if (!busy.current) call(api(`/drills/maths/${run.id}/answer`, { method: 'POST', json: { number: run.number, answer: text } })); };
  // A click next to the field would take the focus away for a moment, and a fast Enter would be lost.
  const keepFocus = (e: MouseEvent): void => { if (e.target !== input.current) e.preventDefault(); };
  return (
    <form className="maths" onMouseDown={keepFocus} onSubmit={(e) => { e.preventDefault(); answer(); }}>
      <div className="exercise-head"><span className="label">Question {run.number}</span><Clock endsAt={endsAt} late={10_000} onEnd={() => { if (!busy.current) call(api(`/drills/maths/${run.id}`)); }} /></div>
      <div className="maths-question" aria-live="polite">{run.question}</div>
      {/* The focus never leaves the field, so every key counts. */}
      <input ref={input} autoFocus className="input mono" autoComplete="off" aria-label="Your answer" value={text} onChange={(e) => setText(e.target.value)} onBlur={() => setTimeout(() => input.current?.focus())} />
      <p className={error ? 'error' : 'muted'} role={error ? 'alert' : undefined}>{error || 'Enter goes on. An empty field skips the question.'}</p>
    </form>
  );
}

function Result({ result: r, onAgain, onBack, level, minutes }: { result: MathsResult; onAgain: () => void; onBack: () => void; level: number; minutes: number }) {
  return (
    <>
      <div className="maths-result">
        <div className="score-points"><strong>{r.points}</strong><span>{r.points === 1 ? 'point' : 'points'}</span></div>
        <dl className="score-facts">
          <div><dt>Right</dt><dd>{r.right}</dd></div><div><dt>Wrong</dt><dd>{r.wrong}</dd></div><div><dt>Skipped</dt><dd>{r.skipped}</dd></div>
          <div><dt>Per question</dt><dd>{r.secondsPerQuestion === null ? '–' : `${r.secondsPerQuestion.toFixed(1)} s`}</dd></div>
        </dl>
      </div>
      <History level={level} minutes={minutes} />
      {r.mistakes.length > 0 && (
        <div className="group-card">
          <table className="table mistakes">
            <thead><tr><th scope="col">Question</th><th scope="col" className="right">Your answer</th><th scope="col" className="right">Right answer</th></tr></thead>
            <tbody>{r.mistakes.map((m, i) => <tr key={i}><th scope="row">{m.question}</th><td className="right error">{m.typed}</td><td className="right">{m.answer}</td></tr>)}</tbody>
          </table>
        </div>
      )}
      <div className="buttons"><button type="button" className="button primary" onClick={onAgain}>Again</button><button type="button" className="button" onClick={onBack}>Other settings</button></div>
    </>
  );
}

export function MathsPage() {
  const [level, setLevel] = useState(1);
  const [minutes, setMinutes] = useState(2);
  const [run, setRun] = useState<Running | null>(null);
  const [result, setResult] = useState<MathsResult | null>(null);
  const [error, setError] = useState('');
  // A reload or the back button leaves the run. It is not saved then.
  useEffect(() => { if (run) setResult(null); }, [run]);
  const start = (): void => {
    api<Running>('/drills/maths', { method: 'POST', json: { level, minutes } }).then((r) => { setError(''); setRun(r); }, (e: Error) => setError(e.message));
  };
  const note = <span className="label">Level {level}, {minutes} minutes</span>;
  if (run) {
    return (
      <DrillPage part="maths" title="Mental maths" note={<>{note}<button type="button" className="button" onClick={() => setRun(null)}>Stop</button></>}>
        <Game key={run.id} first={run} onDone={(r) => { setRun(null); setResult(r); }} />
      </DrillPage>
    );
  }
  if (result) return <DrillPage part="maths" title="Mental maths" note={note}><Result result={result} level={level} minutes={minutes} onAgain={start} onBack={() => setResult(null)} /></DrillPage>;
  return (
    <DrillsPage part="maths">
      <p className="intro">Calculate in your head. A right answer is 1 point, a wrong one is -1, and skipping is 0.</p>
      <section className="maths-settings">
        <div role="group" aria-label="Level" className="options">
          {LEVELS.map(([n, text]) => <button key={n} type="button" aria-pressed={n === level} className={n === level ? 'on' : ''} onClick={() => setLevel(n)}><strong>Level {n}</strong><span className="muted">{text}</span></button>)}
        </div>
        <div className="buttons">
          <div role="group" aria-label="Time" className="chips">
            {MINUTES.map((n) => <button key={n} type="button" className="chip" aria-pressed={n === minutes} onClick={() => setMinutes(n)}>{n} minutes</button>)}
          </div>
          <button type="button" className="button primary start" onClick={start}>Start</button>
        </div>
        {error && <p role="alert" className="error">{error}</p>}
      </section>
      <History key={`${level}-${minutes}`} level={level} minutes={minutes} />
    </DrillsPage>
  );
}
