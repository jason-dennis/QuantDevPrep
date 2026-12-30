import { useState } from 'react';
import type { CodeFile, Notes, WorkspaceView } from '../../../server/api-types.ts';
import { api } from '../api.ts';
import { Inline, Markdown } from '../markdown.tsx';
import { Icon, Tabs, type IconName, type Tone } from '../ui.tsx';
import { ColoredCode } from './ColoredCode.tsx';
import { NotesTab } from './NotesTab.tsx';

export type PanelTab = 'desc' | 'hints' | 'solution' | 'notes';

export function stageState(view: WorkspaceView, n: number): [label: string, icon: IconName, tone: Tone] {
  if (n <= view.stagesPassed) return ['Passed', 'check', 'ok'];
  return n === view.stage ? ['Current', 'right', 'accent'] : ['Locked', 'lock', 'faint'];
}

function Description({ view, open, onToggle }: { view: WorkspaceView; open: Record<number, boolean>; onToggle: (stage: number) => void }) {
  return (
    <div className="panel-body">
      {view.description && <div className="markdown">{<Markdown source={view.description} />}</div>}
      <div className="stage-list">
        {view.stages.map((stage, i) => {
          const n = i + 1;
          const [label, icon, tone] = stageState(view, n);
          if (!stage) {
            return (
              <section key={n} className="stage">
                <div className="stage-head muted"><Icon name={icon} tone={tone} /><span>Stage {n}. Pass stage {n - 1} to reveal it.</span><span className="label">Locked</span></div>
              </section>
            );
          }
          return (
            <section key={n} className={`stage ${label === 'Current' ? 'current' : ''}`}>
              <button type="button" className="stage-head" aria-expanded={!!open[n]} onClick={() => onToggle(n)}>
                <Icon name={icon} tone={tone} /><strong>{n}. {stage.title}</strong><span className={`label ${tone}`}>{label}</span>
              </button>
              {open[n] && <div className="stage-text markdown"><Markdown source={stage.description} /></div>}
            </section>
          );
        })}
      </div>
    </div>
  );
}

function Hints({ view, onShow }: { view: WorkspaceView; onShow: (hints: string[]) => void }) {
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');
  const next = view.hints.length + 1;
  const show = async (): Promise<void> => {
    setBusy(true);
    try {
      onShow((await api<{ hints: string[] }>(`/problems/${view.id}/hints`, { method: 'POST', json: { stage: view.stage, count: next } })).hints);
      setError('');
    } catch (e) {
      setError((e as Error).message);
    }
    setBusy(false);
  };
  return (
    <div className="panel-body hints">
      <div className="label">{view.totalHints > 0 ? `Stage ${view.stage} hints: ${view.hints.length} of ${view.totalHints} shown` : `Stage ${view.stage} has no hints.`}</div>
      {view.hints.map((hint, i) => <div key={i} className="hint"><span>{i + 1}</span><span><Inline text={hint.trim()} /></span></div>)}
      {next <= view.totalHints && <button type="button" className="button" disabled={busy} onClick={() => void show()}>Show hint {next}</button>}
      {error && <p className="error">{error}</p>}
    </div>
  );
}

function Solution({ view }: { view: WorkspaceView }) {
  const [state, setState] = useState<'hidden' | 'ask' | CodeFile[]>('hidden');
  const [index, setIndex] = useState(0);
  const [error, setError] = useState('');
  const show = (): void => {
    // The solution is only requested now, after the confirmation.
    api<{ files: CodeFile[] }>(`/problems/${view.id}/solution?stage=${view.stage}`).then(
      ({ files }) => { setState(files); setError(''); }, (e: Error) => setError(e.message));
  };
  if (state === 'hidden') {
    return (
      <div className="panel-body">
        <h2>Model solution, stage {view.stage}</h2>
        <p>The solution is hidden while you work on this stage.</p>
        <button type="button" className="button" onClick={() => setState('ask')}>Show solution</button>
      </div>
    );
  }
  if (state === 'ask') {
    return (
      <div className="panel-body">
        <div className="ask-solution">
          <h2>Show the solution for stage {view.stage}?</h2>
          <p>You will see a complete implementation of this stage. Your own code is not changed.</p>
          {error && <p className="error">{error}</p>}
          <div className="buttons">
            <button type="button" className="button primary" onClick={show}>Show solution</button>
            <button type="button" className="button" onClick={() => setState('hidden')}>Keep it hidden</button>
          </div>
        </div>
      </div>
    );
  }
  const file = state[index] ?? state[0]!;
  return (
    <div className="panel-body">
      <div className="solution-head"><h2>Model solution, stage {view.stage}</h2><button type="button" className="button" onClick={() => setState('hidden')}>Hide</button></div>
      {state.length > 1 && (
        <div className="chips" role="group" aria-label="File">
          {state.map((f, i) => <button key={f.path} type="button" className="chip mono" aria-pressed={f === file} onClick={() => setIndex(i)}>{f.path}</button>)}
        </div>
      )}
      <ColoredCode language={view.language} text={file.content} label={file.path} />
    </div>
  );
}

export function ProblemPanel({ view, tab, onTab, open, onToggle, onHints, notes, onNotes }: {
  view: WorkspaceView; tab: PanelTab; onTab: (tab: PanelTab) => void;
  open: Record<number, boolean>; onToggle: (stage: number) => void;
  onHints: (hints: string[]) => void; notes: Notes; onNotes: (notes: Notes) => void;
}) {
  return (
    <>
      <div className="tabs panel-tabs">
        <Tabs<PanelTab>
          value={tab} onChange={onTab}
          items={[
            { id: 'desc', label: 'Description' },
            // An interview has no hints and no solution. The server refuses them too.
            ...(view.interview ? [] : [{ id: 'hints' as const, label: 'Hints' }, { id: 'solution' as const, label: 'Solution' }]),
            { id: 'notes', label: 'Notes' },
          ]}
        />
      </div>
      <div className="scroll">
        {tab === 'desc' && <Description view={view} open={open} onToggle={onToggle} />}
        {tab === 'hints' && <Hints key={view.stage} view={view} onShow={onHints} />}
        {/* Kept while another tab is open, so a solution stays shown until it is hidden or the stage changes. */}
        {!view.interview && <div hidden={tab !== 'solution'}><Solution key={view.stage} view={view} /></div>}
        {tab === 'notes' && <NotesTab notes={notes} onChange={onNotes} />}
      </div>
    </>
  );
}
