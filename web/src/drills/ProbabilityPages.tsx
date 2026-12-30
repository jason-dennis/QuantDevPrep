import { useCallback, useEffect, useState } from 'react';
import { Link } from 'wouter';
import type { ProbabilityList, ProbabilityReply, ProbabilitySolution, ProbabilityState, ProbabilityView } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { Inline, Markdown } from '../markdown.tsx';
import { Icon, Message, type IconName, type Tone } from '../ui.tsx';
import { DrillPage, DrillsPage, useKeys } from './parts.tsx';

const STATES: Record<ProbabilityState, [string, IconName, Tone]> = {
  new: ['New', 'dash', 'muted'], solved: ['Solved', 'check', 'ok'], solved_with_hint: ['Solved with the hint', 'check', 'accent'], shown: ['Answer shown', 'dash', 'muted'],
};
const DIFFICULTIES = ['Easy', 'Medium', 'Hard'];

export function ProbabilityListPage() {
  const { data, error } = useApi<ProbabilityList>('/drills/probability');
  const problems = data?.problems ?? [];
  const topics = [...new Set(problems.map((p) => p.topic))].sort((a, b) => a.localeCompare(b, 'en'));
  return (
    <DrillsPage part="probability" errors={data?.errors ?? []}>
      {error && <Message title="The problems could not be loaded"><p className="muted">{error}</p></Message>}
      {problems.length > 0 && (
        <section className="mixed-start">
          <p className="intro">The topic often says how to solve a problem. “Mixed” gives you new problems in random order and hides their topic.</p>
          <Link className="button primary" href="/drills/probability/mixed">Mixed</Link>
        </section>
      )}
      {topics.map((topic) => {
        const own = problems.filter((p) => p.topic === topic).sort((a, b) => DIFFICULTIES.indexOf(a.difficulty) - DIFFICULTIES.indexOf(b.difficulty) || a.title.localeCompare(b.title, 'en'));
        const solved = own.filter((p) => p.state === 'solved' || p.state === 'solved_with_hint').length;
        return (
          <section key={topic} aria-label={topic}>
            <header className="group-head"><h2 className="group-name">{topic}</h2><span className="muted">{solved} of {own.length} solved</span></header>
            <div className="group-card">
              <table className="problems drill-table probability-list">
                <thead className="hidden-text"><tr><th scope="col">Title</th><th scope="col">Difficulty</th><th scope="col">State</th></tr></thead>
                <tbody>
                  {own.map((p) => {
                    const [label, icon, tone] = STATES[p.state];
                    return (
                      <tr key={p.id}>
                        <th scope="row" className="problem-title"><Link href={`/drills/probability/${p.id}`}>{p.title}</Link></th>
                        <td><span className={`difficulty ${p.difficulty.toLowerCase()}`}>{p.difficulty}</span></td>
                        <td><span className={`status ${tone}`}>{p.state !== 'new' && <Icon name={icon} size={14} />}{label}</span></td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>
          </section>
        );
      })}
    </DrillsPage>
  );
}

function Problem({ view, onNext }: { view: ProbabilityView; onNext?: () => void }) {
  const url = `/drills/probability/${view.id}`;
  const [text, setText] = useState('');
  const [hint, setHint] = useState(view.hint);
  const [wrong, setWrong] = useState('');
  const [solution, setSolution] = useState<{ right: boolean; solution: ProbabilitySolution } | null>(null);
  const [error, setError] = useState('');
  const call = <T,>(path: string, json: object | undefined, done: (answer: T) => void): void => {
    api<T>(`${url}/${path}`, { method: 'POST', ...(json ? { json } : {}) }).then((answer) => { setError(''); done(answer); }, (e: Error) => { setWrong(''); setError(e.message); });
  };
  const check = (): void => {
    if (!text.trim() || solution) return;
    call<ProbabilityReply>('answer', { answer: text }, (r) => (r.solution ? setSolution({ right: true, solution: r.solution }) : setWrong(text.trim())));
  };
  useKeys((e) => {
    if (e.key !== 'Enter' || !solution || !onNext) return;
    e.preventDefault();
    onNext();
  });
  return (
    <>
      <div className="markdown question"><Markdown source={view.question} /></div>
      <form className="answer-form line" onSubmit={(e) => { e.preventDefault(); check(); }}>
        <input autoFocus className="input mono" autoComplete="off" aria-label="Your result" placeholder="12, 0.375, 37.5% or 3/8" readOnly={solution !== null} value={text} onChange={(e) => { setText(e.target.value); setWrong(''); }} />
        {!solution && (
          <>
            <button type="submit" className="button primary">Check <kbd>Enter</kbd></button>
            {!hint && <button type="button" className="button" onClick={() => call<{ hint: string }>('hint', undefined, (r) => setHint(r.hint))}>Hint</button>}
            <button type="button" className="button" onClick={() => call<ProbabilitySolution>('show', undefined, (s) => setSolution({ right: false, solution: s }))}>Show the answer</button>
          </>
        )}
      </form>
      {wrong && !solution && <p role="status" className="status error"><Icon name="x" size={14} />{wrong} is not right. Try again.</p>}
      {error && <p role="alert" className="error">{error}</p>}
      {hint && <div className="hint"><span>Hint</span><span><Inline text={hint} /></span></div>}
      {solution && (
        <section aria-live="polite" className={`feedback ${solution.right ? 'right' : ''}`}>
          <h2>{solution.right && <Icon name="check" tone="ok" />}{solution.right ? 'Right' : 'The answer'}</h2>
          <p className="solution-line"><strong>{solution.solution.answer}</strong> <span className="muted">{solution.solution.topic}</span></p>
          <div className="markdown"><Markdown source={solution.solution.explanation} /></div>
          {onNext ? <button type="button" className="button primary" onClick={onNext}>Next problem <kbd>Enter</kbd></button> : <Link className="button primary" href="/drills/probability">All problems</Link>}
        </section>
      )}
    </>
  );
}

const Difficulty = ({ view }: { view: ProbabilityView }) => <span className={`difficulty ${view.difficulty.toLowerCase()}`}>{view.difficulty}</span>;

export function ProbabilityPage({ id }: { id: string }) {
  const { data, error } = useApi<ProbabilityView>(`/drills/probability/${id}`);
  return (
    <DrillPage part="probability" title={data?.title ?? 'Probability'} note={data && <><Difficulty view={data} /><span className="label">{data.topic}</span></>}>
      {error && <Message title="This problem cannot be shown"><p className="muted">{error}</p></Message>}
      {data && <Problem view={data} />}
    </DrillPage>
  );
}

export function MixedPage() {
  const [view, setView] = useState<ProbabilityView | null | 'none'>(null);
  const [error, setError] = useState('');
  const load = useCallback((except?: string): void => {
    api<{ problem: ProbabilityView | null }>(`/drills/probability-mixed${except ? `?except=${except}` : ''}`).then(({ problem }) => setView(problem ?? 'none'), (e: Error) => setError(e.message));
  }, []);
  useEffect(() => load(), [load]);
  const problem = view === 'none' ? null : view;
  return (
    <DrillPage part="probability" title={problem?.title ?? 'Mixed'} note={problem && <><Difficulty view={problem} /><button type="button" className="button" onClick={() => load(problem.id)}>Another one</button></>}>
      {error && <Message title="The problems could not be loaded"><p className="muted">{error}</p></Message>}
      {view === 'none' && <Message title="No new problems"><p className="muted">You have done all problems. You can repeat them in the list.</p><Link className="button" href="/drills/probability">All problems</Link></Message>}
      {problem && <Problem key={problem.id} view={problem} onNext={() => load(problem.id)} />}
    </DrillPage>
  );
}
