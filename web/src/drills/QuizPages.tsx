import { useEffect, useState } from 'react';
import { Link } from 'wouter';
import type { AskedQuestion, QuizCounts, QuizFeedback, QuizList, QuizReply, QuizStart, QuizSummary } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { count } from '../format.ts';
import { Inline, Markdown } from '../markdown.tsx';
import { Icon, Message } from '../ui.tsx';
import { DrillPage, DrillsPage, Points, useKeys } from './parts.tsx';

function Section({ id, title, counts: c }: { id: string; title: string; counts: QuizCounts }) {
  const empty = c.due === 0 && c.new === 0;
  return (
    <tr>
      <th scope="row">{title}</th>
      <td className={`right ${c.due > 0 ? 'accent' : 'muted'}`}>{c.due}</td><td className="right">{c.new}</td><td className="right">{c.known} of {c.total}</td>
      <td className="right">{empty ? <span className="muted">Nothing due</span> : <Link className="button" href={`/drills/quiz/${id}`} aria-label={`Start ${title}`}>Start</Link>}</td>
    </tr>
  );
}

export function QuizListPage() {
  const { data, error } = useApi<QuizList>('/drills/quiz');
  return (
    <DrillsPage part="quiz" errors={data?.errors ?? []}>
      {error && <Message title="The quiz could not be loaded"><p className="muted">{error}</p></Message>}
      {data && data.sections.length > 0 && (
        <>
          <p className="intro">A question that you know comes back later and later. A question that you do not know comes back on the same day.</p>
          <div className="group-card">
            <table className="problems drill-table quiz-sections">
              <thead><tr><th scope="col">Section</th><th scope="col" className="right">Due</th><th scope="col" className="right">New</th><th scope="col" className="right">Known well</th><th scope="col"><span className="hidden-text">Start</span></th></tr></thead>
              <tbody>
                <Section id="all" title="All sections together" counts={data.all} />
                {data.sections.map((s) => <Section key={s.id} id={s.id} title={s.title} counts={s} />)}
              </tbody>
            </table>
          </div>
        </>
      )}
    </DrillsPage>
  );
}

const Solution = ({ answer, points, explanation }: Omit<QuizFeedback, 'right'>) => (
  <>
    {answer !== null && <p className="solution-line"><span className="muted">Right answer:</span> <strong><Inline text={answer} /></strong></p>}
    {points.length > 0 && <ul className="plain-points">{points.map((p) => <li key={p}><Inline text={p} /></li>)}</ul>}
    <div className="markdown"><Markdown source={explanation} /></div>
  </>
);

function Summary({ summary: s, onAgain }: { summary: QuizSummary; onAgain: () => void }) {
  return (
    <>
      <div className="score-points"><strong>{s.right} of {s.questions}</strong><span>right</span></div>
      {s.wrong.length > 0 && <h2>{count(s.wrong.length, 'question')} to learn</h2>}
      {s.wrong.map((w) => (
        <section key={w.question} className="group-card wrong-one"><div className="markdown"><Markdown source={w.question} /></div><Solution {...w} /></section>
      ))}
      <div className="buttons"><button type="button" className="button primary" onClick={onAgain}>Next session</button><Link className="button" href="/drills/quiz">Back to the sections</Link></div>
    </>
  );
}

function Session({ start, onAgain }: { start: QuizStart; onAgain: () => void }) {
  const [question, setQuestion] = useState<AskedQuestion>(start.next);
  const [text, setText] = useState('');
  const [option, setOption] = useState<number | null>(null);
  /** For an open question, after the answer. */
  const [points, setPoints] = useState<string[] | null>(null);
  const [ticks, setTicks] = useState<boolean[]>([]);
  const [reply, setReply] = useState<Extract<QuizReply, { state: 'answered' }> | null>(null);
  const [summary, setSummary] = useState<QuizSummary | null>(null);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const q = question;

  const send = (path: 'answer' | 'ticks', body: object): void => {
    if (busy) return;
    setBusy(true);
    api<QuizReply>(`/drills/quiz/sessions/${start.id}/${path}`, { method: 'POST', json: { position: q.position, ...body } }).then((r) => {
      setError('');
      if (r.state === 'points') {
        setPoints(r.points);
        setTicks(r.points.map(() => false));
      } else setReply(r);
    }, (e: Error) => { setOption(null); setError(e.message); }).finally(() => setBusy(false));
  };
  const choose = (i: number): void => { if (!reply && !busy) { setOption(i); send('answer', { option: i }); } };
  const next = (): void => {
    if (!reply) return;
    if (reply.next) setQuestion(reply.next);
    else setSummary(reply.summary);
    setReply(null); setPoints(null); setText(''); setOption(null);
  };
  useKeys((e) => {
    if (summary) return;
    const number = Number(e.key);
    if (reply && e.key === 'Enter') {
      e.preventDefault();
      next();
    } else if (!reply && q.type === 'choice' && number >= 1 && number <= q.options.length) choose(number - 1);
    else if (!reply && points) {
      if (number >= 1 && number <= points.length) setTicks(ticks.map((t, i) => (i === number - 1 ? !t : t)));
      else if (e.key === 'Enter') {
        e.preventDefault();
        send('ticks', { ticks });
      }
    }
  });

  if (summary) return <Summary summary={summary} onAgain={onAgain} />;
  const right = reply?.feedback.answer;
  return (
    <>
      <div className="exercise-head">
        <span className="label">Question {q.position} of {q.total}</span><span className="label">{q.section}{q.again && ', once more'}</span>
      </div>
      <div className="markdown question"><Markdown source={q.question} /></div>
      {q.type === 'choice' && (
        <div role="group" aria-label="Options" className="options">
          {q.options.map((o, i) => (
            <button key={o} type="button" aria-disabled={reply !== null} className={!reply ? (i === option ? 'on' : '') : o === right ? 'right-one' : i === option ? 'wrong-option' : ''} onClick={() => choose(i)}>
              <kbd>{i + 1}</kbd><span><Inline text={o} /></span>
              {reply && o === right && <Icon name="check" tone="ok" />}{reply && i === option && o !== right && <Icon name="x" tone="error" />}
            </button>
          ))}
        </div>
      )}
      {q.type !== 'choice' && !points && (
        <form key={q.position} className="answer-form" onSubmit={(e) => { e.preventDefault(); if (!reply) send('answer', { answer: text }); }}>
          {q.type === 'open'
            ? <textarea autoFocus className="text-area" rows={6} aria-label="Your answer" placeholder="Answer in a few sentences" value={text} onChange={(e) => setText(e.target.value)}
                onKeyDown={(e) => { if (e.key === 'Enter' && (e.ctrlKey || e.metaKey)) { e.preventDefault(); send('answer', { answer: text }); } }} />
            : <input autoFocus className="input mono" autoComplete="off" spellCheck={false} aria-label="Your answer" placeholder={q.type === 'number' ? 'A number' : 'What it prints'} readOnly={reply !== null} value={text} onChange={(e) => setText(e.target.value)} />}
          {!reply && <button type="submit" className="button primary" disabled={busy}>{q.type === 'open' ? <>Show the points <kbd>Ctrl+Enter</kbd></> : <>Check <kbd>Enter</kbd></>}</button>}
        </form>
      )}
      {points && (
        <>
          <div className="own-answer">{text}</div>
          <h2>Which of these did you have?</h2>
          <Points points={points} ticks={ticks} {...(reply ? {} : { onChange: setTicks })} />
          {!reply && <div className="buttons"><button type="button" className="button primary" disabled={busy} onClick={() => send('ticks', { ticks })}>Done <kbd>Enter</kbd></button><span className="muted hint-text">2 of 3 count as right.</span></div>}
        </>
      )}
      {error && <p role="alert" className="error">{error}</p>}
      {reply && (
        <section aria-live="polite" className={`feedback ${reply.feedback.right ? 'right' : 'wrong'}`}>
          <h2><Icon name={reply.feedback.right ? 'check' : 'x'} tone={reply.feedback.right ? 'ok' : 'error'} />{reply.feedback.right ? 'Right' : 'Wrong'}</h2>
          <Solution {...reply.feedback} points={[]} />
          <button type="button" className="button primary" onClick={next}>{reply.next ? 'Next' : 'Finish'} <kbd>Enter</kbd></button>
        </section>
      )}
    </>
  );
}

export function QuizSessionPage({ section }: { section: string }) {
  const [round, setRound] = useState(0);
  const [start, setStart] = useState<QuizStart | null>(null);
  const [error, setError] = useState('');
  useEffect(() => {
    let current = true;
    api<QuizStart>('/drills/quiz/sessions', { method: 'POST', json: section === 'all' ? {} : { section } }).then(
      (s) => { if (current) setStart(s); }, (e: Error) => { if (current) { setStart(null); setError(e.message); } });
    return () => { current = false; };
  }, [section, round]);
  return (
    <DrillPage part="quiz" title="Quiz">
      {start ? <Session key={start.id} start={start} onAgain={() => setRound(round + 1)} />
        : error && <Message title="No session"><p className="muted">{error}</p><Link className="button" href="/drills/quiz">Back to the sections</Link></Message>}
    </DrillPage>
  );
}
