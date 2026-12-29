import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { Link } from 'wouter';
import type { ChallengeRunState, ChallengeView, SetName } from '../../../server/api-types.ts';
import { api, useTitle } from '../api.ts';
import { points } from '../format.ts';
import { LANGUAGE_NAMES, setLanguage } from '../language.tsx';
import { Ask, Icon, Message, Sidebar } from '../ui.tsx';
import { allSaved, useAutosave } from '../workspace/autosave.ts';
import { Editor } from '../workspace/Editor.tsx';
import { Splitter } from '../workspace/Splitter.tsx';
import { ChallengePanel, type PanelTab } from './ChallengePanel.tsx';
import { ChallengeResults, finalRun, firstTab, type ResultTab } from './ChallengeResults.tsx';

type Question = { kind: 'final' } | { kind: 'reset' } | { kind: 'use'; code: string };

function Challenge({ initial }: { initial: ChallengeView }) {
  const { id } = initial;
  const strategy = initial.files[0]!.path;
  const [view, setView] = useState(initial);
  const [panel, setPanel] = useState<PanelTab>('statement');
  const [file, setFile] = useState(strategy);
  const [target, setTarget] = useState<{ path: string; line: number } | null>(null);
  const [replacement, setReplacement] = useState<{ path: string; content: string } | null>(null);
  const [question, setQuestion] = useState<Question | null>(null);
  const [resultTab, setResultTab] = useState<ResultTab>('result');
  const [run, setRun] = useState<ChallengeRunState | null>(null);
  const [runId, setRunId] = useState(initial.run);
  const [starting, setStarting] = useState(false);
  const [left, setLeft] = useState(500);
  const [bottom, setBottom] = useState<number | null>(null);
  const [code, saveError] = useAutosave<{ code: string }>((change, keepalive) => api(`/challenges/${id}/code`, { method: 'PUT', json: change, keepalive }));
  useTitle(view.title);
  // The way back leads to the list that this challenge is in.
  useEffect(() => { setLanguage(initial.language); }, [initial.language]);

  const final = finalRun(view);
  const busy = starting || (runId !== null && (run === null || run.step === 'running'));
  const start = async (kind: SetName): Promise<void> => {
    if (busy) return;
    setStarting(true);
    setRun({ step: 'running', kind, steps: {} });
    setResultTab('result');
    await allSaved();
    const change = code.take();
    try {
      setRunId((await api<{ id: string }>(`/challenges/${id}/runs`, { method: 'POST', json: { kind, ...change } })).id);
    } catch (error) {
      code.giveBack(change);
      setRunId(null);
      setRun({ step: 'error', kind, message: (error as Error).message });
    }
    setStarting(false);
  };

  useEffect(() => {
    if (!runId) return;
    let current = true;
    const events = new EventSource(`/api/challenge-runs/${runId}/events`);
    events.onmessage = (event: MessageEvent<string>) => {
      const state = JSON.parse(event.data) as ChallengeRunState;
      if (state.step === 'running') return setRun(state);
      events.close();
      const show = (): void => {
        if (!current) return;
        setRun(state);
        setResultTab(firstTab(state));
      };
      // The history and the best score come from the server, and are shown together with the result.
      api<ChallengeView>(`/challenges/${id}`).then((next) => { if (current) setView(next); }, () => undefined).finally(show);
    };
    events.onerror = () => {
      if (events.readyState !== EventSource.CLOSED) return;
      setRun((r) => ({ step: 'error', kind: r?.kind ?? 'practice', message: 'This run is no longer available, because QuantDevPrep was restarted.' }));
    };
    return () => { current = false; events.close(); };
  }, [runId, id]);

  // Before the editor sees the keys, because it uses Ctrl+Enter itself.
  const startRef = useRef(start);
  useEffect(() => { startRef.current = start; });
  useEffect(() => {
    const key = (e: KeyboardEvent): void => {
      if (e.key !== 'Enter' || !(e.ctrlKey || e.metaKey) || e.altKey) return;
      e.preventDefault();
      e.stopPropagation();
      if (!e.repeat && !document.querySelector('dialog[open]')) void startRef.current(e.shiftKey ? 'score' : 'practice');
    };
    window.addEventListener('keydown', key, true);
    return () => window.removeEventListener('keydown', key, true);
  }, []);

  const openLine = (path: string, line: number): void => {
    if (!view.files.some((f) => f.path === path)) return;
    setFile(path);
    setTarget({ path, line });
  };
  const replace = (content: string): void => {
    setFile(strategy);
    setReplacement({ path: strategy, content });
  };
  const marks = useMemo(() => {
    const found: Record<string, number[]> = {};
    const add = (path: string, line: number): void => { if (path) (found[path] ??= []).push(line); };
    if (run?.step !== 'done') return found;
    const diagnostics = run.kind === 'practice' ? run.result.compile.diagnostics : run.result.diagnostics;
    for (const d of diagnostics) if (d.kind === 'error') add(d.file, d.line);
    if (run.kind === 'practice') for (const s of Object.values(run.result.sanitizers ?? {})) for (const r of s.reports) add(r.file, r.line);
    return found;
  }, [run]);
  const onEdit = useCallback((_path: string, content: string) => code.change({ code: content }), [code]);
  const best = view.history.reduce<number | null>((max, r) => (r.kind === 'score' && r.points !== null ? Math.max(max ?? 0, r.points) : max), null);
  const height = bottom ?? (run?.step === 'done' ? 420 : 290);

  return (
    <>
      <header className="workspace-header">
        <div className="crumbs"><Link href="/trading">Trading</Link><span aria-hidden="true" className="faint">/</span><h1>{view.title}</h1></div>
        <span className="muted">{LANGUAGE_NAMES[view.language]}, {view.difficulty}</span>
        <div className="stage-chips">
          <span>{best === null ? 'Not scored yet' : `Best score ${points(best)}`}</span>
          {final && <span className="current">Final {points(final.points!)}</span>}
        </div>
        {saveError && <span role="alert" className="error save-error" title={saveError}>Not saved, trying again: {saveError}</span>}
        <div className="page-actions">
          <button type="button" className="button" disabled={busy} title="Run the practice days, with all details" onClick={() => void start('practice')}>Practice <kbd>Ctrl+Enter</kbd></button>
          <button type="button" className="button primary" disabled={busy} title="Run other days, and save the points" onClick={() => void start('score')}>Score <kbd>Ctrl+Shift+Enter</kbd></button>
          <button type="button" className="button" disabled={busy || final !== undefined} title={final ? 'You have already done the final run' : 'Run new days, only once'} onClick={() => setQuestion({ kind: 'final' })}>Final</button>
        </div>
      </header>
      <div className="columns">
        <section aria-label="Challenge" className="problem-panel" style={{ width: left }}>
          <ChallengePanel
            view={view} tab={panel} onTab={setPanel} onHints={(hints) => setView((v) => ({ ...v, hints }))}
            onUse={(old) => setQuestion({ kind: 'use', code: old })}
          />
        </section>
        <Splitter axis="x" value={left} min={340} max={680} label="Resize challenge panel, use left and right arrow keys" onChange={setLeft} />
        <div className="workspace-right">
          <section aria-label="Editor" className="editor">
            <div className="editor-main">
              <div className="file-tabs">
                {view.files.map((f) => (
                  <button key={f.path} type="button" aria-pressed={f.path === file} onClick={() => setFile(f.path)}>
                    {f.path}{f.readOnly && <Icon name="lock" size={13} tone="faint" />}
                  </button>
                ))}
                {file === strategy
                  ? <button type="button" className="reset" onClick={() => setQuestion({ kind: 'reset' })}>Reset to starter</button>
                  : <span className="read-only">Read-only</span>}
              </div>
              <Editor language={view.language} files={view.files} path={file} marks={marks} target={target} onEdit={onEdit} replacement={replacement} />
            </div>
          </section>
          <Splitter axis="y" value={height} min={140} max={560} label="Resize results panel, use up and down arrow keys" onChange={setBottom} />
          <section aria-label="Results" className="results" style={{ height }}>
            <ChallengeResults view={view} run={run} tab={resultTab} onTab={setResultTab} onOpen={openLine} />
          </section>
        </div>
      </div>
      {question?.kind === 'final' && (
        <Ask title="Start the final run?" confirm="Start final run" onConfirm={() => void start('final')} onClose={() => setQuestion(null)}>
          <p>You can do this only once for this challenge. These days show how good your strategy is on new data.</p>
        </Ask>
      )}
      {question?.kind === 'reset' && (
        <Ask title="Reset to the starter?" confirm="Reset" onConfirm={() => replace(view.starter)} onClose={() => setQuestion(null)}>
          <p>Your current code is replaced. Undo in the editor brings it back until you leave this page.</p>
        </Ask>
      )}
      {question?.kind === 'use' && (
        <Ask title="Use this code again?" confirm="Use this code" onConfirm={() => replace(question.code)} onClose={() => setQuestion(null)}>
          <p>It replaces your current code in the editor. Undo in the editor brings it back until you leave this page.</p>
        </Ask>
      )}
    </>
  );
}

export default function ChallengePage({ id }: { id: string }) {
  const [initial, setInitial] = useState<ChallengeView | null>(null);
  const [error, setError] = useState('');
  useEffect(() => {
    let current = true;
    // Coming back quickly must not load code from before the last edit.
    void allSaved().then(() => api<ChallengeView>(`/challenges/${id}`)).then(
      (view) => { if (current) setInitial(view); }, (e: Error) => { if (current) setError(e.message); });
    return () => { current = false; };
  }, [id]);
  return (
    <div className="page">
      <Sidebar section="trading" collapsed />
      <main>
        {error && <Message title="This challenge cannot be shown"><p className="muted">{error}</p><Link className="button" href="/trading">Go to the challenges</Link></Message>}
        {initial && <Challenge initial={initial} />}
      </main>
    </div>
  );
}
