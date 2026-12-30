import { useState } from 'react';
import { Link } from 'wouter';
import type { StructureList, StructureStep, StructureTry, StructureView } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { count, dateTime } from '../format.ts';
import { Inline, Markdown } from '../markdown.tsx';
import { Icon, Message } from '../ui.tsx';
import { DrillPage, DrillsPage, Points, ShownTime } from './parts.tsx';

const MINUTES = 5;
const CHANGE_MINUTES = 3;
const DIFFICULTIES = ['Easy', 'Medium', 'Hard'];

export function StructureListPage() {
  const { data, error } = useApi<StructureList>('/drills/structures');
  const rows = [...(data?.scenarios ?? [])].sort((a, b) => DIFFICULTIES.indexOf(a.difficulty) - DIFFICULTIES.indexOf(b.difficulty) || a.title.localeCompare(b.title, 'en'));
  return (
    <DrillsPage part="structures" errors={data?.errors ?? []}>
      {error && <Message title="The scenarios could not be loaded"><p className="muted">{error}</p></Message>}
      {rows.length > 0 && (
        <>
          <p className="intro">Read what a program has to do, and write which data structures you take and why. Then compare your answer, and see what changes.</p>
          <div className="group-card">
            <table className="problems drill-table structure-list">
              <thead><tr><th scope="col">Scenario</th><th scope="col">Difficulty</th><th scope="col" className="right">Best result</th></tr></thead>
              <tbody>
                {rows.map((s) => (
                  <tr key={s.id}>
                    <th scope="row" className="problem-title"><Link href={`/drills/structures/${s.id}`}>{s.title}</Link></th>
                    <td><span className={`difficulty ${s.difficulty.toLowerCase()}`}>{s.difficulty}</span></td>
                    <td className="right">{s.best ? `${s.best.ticks} of ${s.best.points} points` : <span className="muted">Not done yet</span>}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </>
      )}
    </DrillsPage>
  );
}

function AnswerForm({ label, minutes, busy, onSend }: { label: string; minutes: number; busy: boolean; onSend: (answer: string) => void }) {
  const [text, setText] = useState('');
  return (
    <form className="answer-form" onSubmit={(e) => { e.preventDefault(); onSend(text); }}>
      <div className="exercise-head"><h2>{label}</h2><ShownTime minutes={minutes} /></div>
      <textarea autoFocus className="text-area" rows={7} maxLength={20_000} aria-label="Your answer" value={text} onChange={(e) => setText(e.target.value)}
        onKeyDown={(e) => { if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) { e.preventDefault(); onSend(text); } }} />
      <button type="submit" className="button primary" disabled={busy || !text.trim()}>Compare <kbd>Ctrl+Enter</kbd></button>
    </form>
  );
}

/** What the user wrote next to a good answer, and the points to tick. */
function Compare({ part, busy, onTicks }: { part: StructureTry['first'] | NonNullable<NonNullable<StructureTry['change']>['answered']>; busy: boolean; onTicks: (ticks: boolean[]) => void }) {
  const [ticks, setTicks] = useState<boolean[]>(part.points.map(() => false));
  const done = part.ticks !== null;
  return (
    <>
      <div className="both-answers">
        <section><h3 className="label">Your answer</h3><div className="own-answer">{part.answer}</div></section>
        <section><h3 className="label">A good answer</h3><div className="own-answer good markdown"><Markdown source={part.solution} /></div></section>
      </div>
      <h2>{done ? 'The points' : 'Which of these points did you have?'}</h2>
      <Points points={part.points} ticks={part.ticks ?? ticks} {...(done ? {} : { onChange: setTicks })} />
      {'trap' in part && <p className="trap"><Icon name="warn" tone="accent" /><span><strong>A common wrong choice:</strong> <Inline text={part.trap} /></span></p>}
      {!done && <button type="button" className="button primary" disabled={busy} onClick={() => onTicks(ticks)}>Continue</button>}
    </>
  );
}

function Try({ attempt: t, busy, onStep }: { attempt: StructureTry; busy: boolean; onStep: (step: StructureStep) => void }) {
  return (
    <>
      <Compare part={t.first} busy={busy} onTicks={(ticks) => onStep({ ticks })} />
      {t.change && (
        <section className="change-part">
          <h2 className="change-title">Now something changes</h2>
          <div className="markdown question"><Markdown source={t.change.story} /></div>
          {t.change.answered ? <Compare key="change" part={t.change.answered} busy={busy} onTicks={(ticks) => onStep({ ticks })} />
            : <AnswerForm label="What do you change, and why?" minutes={CHANGE_MINUTES} busy={busy} onSend={(answer) => onStep({ answer })} />}
        </section>
      )}
    </>
  );
}

function Scenario({ initial }: { initial: StructureView }) {
  const [attempt, setAttempt] = useState(initial.current);
  const [earlier, setEarlier] = useState(initial.earlier);
  const [open, setOpen] = useState<number | null>(null);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const send = (path: string, json: object): void => {
    setBusy(true);
    api<StructureTry>(`/drills/${path}`, { method: 'POST', json }).then((t) => { setAttempt(t); setError(''); }, (e: Error) => setError(e.message)).finally(() => setBusy(false));
  };
  const again = (): void => {
    if (attempt) setEarlier([attempt, ...earlier]);
    setAttempt(null);
  };
  return (
    <>
      <div className="markdown question"><Markdown source={initial.story} /></div>
      <ul className="operations">{initial.operations.map((o) => <li key={o}><Inline text={o} /></li>)}</ul>
      {attempt ? <Try key={attempt.id} attempt={attempt} busy={busy} onStep={(step) => send(`structure-tries/${attempt.id}`, step)} />
        : <AnswerForm key={earlier.length} label="Which structures do you take, and why?" minutes={MINUTES} busy={busy} onSend={(answer) => send(`structures/${initial.id}/tries`, { answer })} />}
      {error && <p role="alert" className="error">{error}</p>}
      {attempt?.result && (
        <section className="feedback right">
          <div className="score-points"><strong>{attempt.result.ticks} of {attempt.result.points}</strong><span>points</span></div>
          <div className="buttons"><Link className="button primary" href="/drills/structures">All scenarios</Link><button type="button" className="button" onClick={again}>Try it again</button></div>
        </section>
      )}
      {/* Earlier answers contain the solution, so they stay closed until they are asked for. */}
      {earlier.length > 0 && (
        <section className="stage-list">
          <h2>{count(earlier.length, 'earlier answer')}</h2>
          {earlier.map((t) => (
            <div key={t.id} className="stage">
              <button type="button" className="stage-head" aria-expanded={open === t.id} onClick={() => setOpen(open === t.id ? null : t.id)}>
                <Icon name={open === t.id ? 'down' : 'right'} size={14} tone="muted" /><strong>{dateTime(t.date)}</strong><span className="label">{t.result!.ticks} of {t.result!.points} points</span>
              </button>
              {open === t.id && <div className="stage-text exercise-inner"><Try attempt={t} busy={false} onStep={() => undefined} /></div>}
            </div>
          ))}
        </section>
      )}
    </>
  );
}

export function StructurePage({ id }: { id: string }) {
  const { data, error } = useApi<StructureView>(`/drills/structures/${id}`);
  return (
    <DrillPage part="structures" title={data?.title ?? 'Choose the structure'} note={data && <span className={`difficulty ${data.difficulty.toLowerCase()}`}>{data.difficulty}</span>}>
      {error && <Message title="This scenario cannot be shown"><p className="muted">{error}</p></Message>}
      {data && <Scenario initial={data} />}
    </DrillPage>
  );
}
