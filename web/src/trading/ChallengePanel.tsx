// The left side of a challenge: statement, hints with the reference strategy, and history.
import { useEffect, useState } from 'react';
import type { ChallengeView, ScoredRow } from '../../../server/api-types.ts';
import { api } from '../api.ts';
import { dateTime, points, seconds } from '../format.ts';
import { Inline, Markdown } from '../markdown.tsx';
import { Icon, Tabs } from '../ui.tsx';
import { ColoredCode } from '../workspace/ColoredCode.tsx';
import { LineChart } from './charts.tsx';

export type PanelTab = 'statement' | 'hints' | 'history';

function Hints({ view, onShow }: { view: ChallengeView; onShow: (hints: string[]) => void }) {
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const next = view.hints.length + 1;
  const show = async (): Promise<void> => {
    setBusy(true);
    try {
      onShow((await api<{ hints: string[] }>(`/challenges/${view.id}/hints`, { method: 'POST', json: { count: next } })).hints);
      setError('');
    } catch (e) {
      setError((e as Error).message);
    }
    setBusy(false);
  };
  return (
    <>
      <div className="label">Hints: {view.hints.length} of {view.totalHints} shown</div>
      {view.hints.map((hint, i) => <div key={i} className="hint"><span>{i + 1}</span><span><Inline text={hint.trim()} /></span></div>)}
      {next <= view.totalHints && <button type="button" className="button" disabled={busy} onClick={() => void show()}>Show hint {next}</button>}
      {error && <p className="error">{error}</p>}
    </>
  );
}

function Reference({ view }: { view: ChallengeView }) {
  const [state, setState] = useState<'hidden' | 'ask' | { code: string }>('hidden');
  const [error, setError] = useState('');
  // It is only requested now, after the confirmation.
  const show = (): void => {
    api<{ code: string }>(`/challenges/${view.id}/reference`).then((answer) => { setState(answer); setError(''); }, (e: Error) => setError(e.message));
  };
  if (state === 'hidden') return <button type="button" className="button" onClick={() => setState('ask')}>Show the reference strategy</button>;
  if (state === 'ask') {
    const done = view.history.some((r) => r.kind === 'final' && r.points !== null);
    return (
      <div className="ask-solution">
        <h2>Show the reference strategy?</h2>
        <p>You will see the complete strategy that gets 100 points. Your own code is not changed.</p>
        {!done && <p>You have not done the final run yet. It is better to do it first, because afterwards it no longer shows how good your own ideas are.</p>}
        {error && <p className="error">{error}</p>}
        <div className="buttons">
          <button type="button" className="button primary" onClick={show}>Show strategy</button>
          <button type="button" className="button" onClick={() => setState('hidden')}>Keep it hidden</button>
        </div>
      </div>
    );
  }
  return (
    <>
      <div className="solution-head"><h2>Reference strategy</h2><button type="button" className="button" onClick={() => setState('hidden')}>Hide</button></div>
      <ColoredCode language={view.language} text={state.code} label="Reference strategy" />
    </>
  );
}

function OldRun({ view, row, onUse }: { view: ChallengeView; row: ScoredRow; onUse: (code: string) => void }) {
  const [code, setCode] = useState<string | null>(null);
  const [error, setError] = useState('');
  useEffect(() => {
    let current = true;
    api<{ code: string }>(`/challenges/${view.id}/history/${row.id}`).then(
      (answer) => { if (current) setCode(answer.code); }, (e: Error) => { if (current) setError(e.message); });
    return () => { current = false; };
  }, [view.id, row.id]);
  return (
    <div className="old-run">
      {row.error && <p className="error">{row.error}</p>}
      {row.ms !== null && <p className="muted">Finished in {seconds(row.ms)}.</p>}
      {error && <p className="error">{error}</p>}
      {code !== null && <button type="button" className="button" onClick={() => onUse(code)}>Use this code again</button>}
      {code !== null && <ColoredCode language={view.language} text={code} label="Code of this run" />}
    </div>
  );
}

function History({ view, onUse }: { view: ChallengeView; onUse: (code: string) => void }) {
  const [open, setOpen] = useState<number | null>(null);
  if (view.history.length === 0) return <p className="muted">No score or final run yet. Practice runs are not saved.</p>;
  const scores = view.history.filter((r) => r.kind === 'score' && r.points !== null).reverse();
  return (
    <>
      {scores.length > 0 && (
        <LineChart label="Points of your score runs" values={scores.map((r) => r.points)} format={points} describe={(i) => dateTime(scores[i]!.date)} dots={scores.length <= 40} />
      )}
      <div className="stage-list">
        {view.history.map((row) => (
          <section key={row.id} className="stage">
            <button type="button" className="stage-head" aria-expanded={open === row.id} onClick={() => setOpen(open === row.id ? null : row.id)}>
              <Icon name={open === row.id ? 'down' : 'right'} size={14} tone="muted" />
              <strong>{row.kind === 'final' ? 'Final' : 'Score'}</strong>
              <span className="muted">{dateTime(row.date)}</span>
              <span className={`history-points ${row.points === null ? 'error' : ''}`}>{row.points === null ? 'No points' : `${points(row.points)} points`}</span>
            </button>
            {open === row.id && <OldRun view={view} row={row} onUse={onUse} />}
          </section>
        ))}
      </div>
    </>
  );
}

export function ChallengePanel({ view, tab, onTab, onHints, onUse }: {
  view: ChallengeView; tab: PanelTab; onTab: (tab: PanelTab) => void; onHints: (hints: string[]) => void; onUse: (code: string) => void;
}) {
  return (
    <>
      <div className="tabs panel-tabs">
        <Tabs<PanelTab> value={tab} onChange={onTab} items={[{ id: 'statement', label: 'Statement' }, { id: 'hints', label: 'Hints' }, { id: 'history', label: 'History' }]} />
      </div>
      <div className="scroll">
        {tab === 'statement' && <div className="panel-body"><div className="markdown"><Markdown source={view.description} /></div></div>}
        {/* Kept while another tab is open, so the reference stays shown until it is hidden. */}
        <div hidden={tab !== 'hints'}><div className="panel-body hints"><Hints view={view} onShow={onHints} /><Reference view={view} /></div></div>
        {tab === 'history' && <div className="panel-body"><History view={view} onUse={onUse} /></div>}
      </div>
    </>
  );
}
