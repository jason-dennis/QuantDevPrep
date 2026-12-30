import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import { Link, Redirect } from 'wouter';
import type { JobKind, Notes, RunState, WorkspaceView } from '../../../server/api-types.ts';
import { api, useTitle } from '../api.ts';
import { Clock } from '../interviews/Clock.tsx';
import { LANGUAGE_NAMES, setLanguage } from '../language.tsx';
import { Ask, Icon, Message, Sidebar } from '../ui.tsx';
import { allSaved, useAutosave } from './autosave.ts';
import { Editor } from './Editor.tsx';
import { ProblemPanel, stageState, type PanelTab } from './ProblemPanel.tsx';
import { firstTab, Results, type ResultTab } from './Results.tsx';
import { Splitter } from './Splitter.tsx';

type File = WorkspaceView['files'][number];
const SOURCE = /\.(cpp|cc|cxx|py)$/;
const baseName = (path: string): string => path.split('/').pop()!;

/** The file to start with, and the tabs that are open next to it. */
function firstFiles(files: File[]): { file: string; tabs: string[] } {
  const editable = files.filter((f) => !f.readOnly).map((f) => f.path);
  const file = editable.find((p) => SOURCE.test(p)) ?? editable[0]!;
  const headers = editable.filter((p) => p !== file && !SOURCE.test(p));
  const stem = (path: string | undefined): string | undefined => path?.split('/').pop()!.replace(/\.\w+$/, '');
  const header = headers.find((p) => stem(p) === stem(file)) ?? headers[0];
  const readOnly = files.find((f) => f.readOnly && !f.path.startsWith('tests/'))?.path;
  return { file, tabs: [header, file, readOnly].filter((p) => p !== undefined) };
}

/** The stage to work on is open. Nothing is once the problem is solved. */
const openStages = (view: WorkspaceView): Record<number, boolean> => (view.stagesPassed < view.stages.length ? { [view.stage]: true } : {});

function FileTree({ files, current, onOpen }: { files: File[]; current: string; onOpen: (path: string) => void }) {
  const folders = new Map<string, File[]>();
  for (const file of files) {
    const folder = file.path.includes('/') ? `${file.path.slice(0, file.path.lastIndexOf('/'))}/` : '';
    folders.set(folder, [...(folders.get(folder) ?? []), file]);
  }
  return (
    <div className="file-tree">
      {[...folders].sort(([a], [b]) => a.localeCompare(b, 'en')).map(([folder, inside]) => (
        <div key={folder}>
          {folder && <div className="folder">{folder}</div>}
          {inside.map((f) => (
            <button key={f.path} type="button" title={f.readOnly ? `${f.path}, read-only` : f.path} aria-current={f.path === current || undefined} onClick={() => onOpen(f.path)}>
              <span>{baseName(f.path)}</span>{f.readOnly && <Icon name="lock" size={13} tone="faint" />}
            </button>
          ))}
        </div>
      ))}
    </div>
  );
}

function Banner({ view, stage, onRead }: { view: WorkspaceView; stage: number; onRead: () => void }) {
  const next = stage < view.stages.length ? view.stages[stage] : undefined;
  const last = stage === view.stages.length;
  return (
    <div role="status" className="banner">
      <Icon name="check" size={18} tone="ok" />
      <strong>{last ? (stage === 1 ? 'The only stage is completed' : `All ${stage} stages completed`) : `Stage ${stage} passed`}</strong>
      <span>{last ? `${view.title} is marked as solved.` : next ? `Stage ${stage + 1} is unlocked: ${next.title}.` : ''}</span>
      <span className="buttons">
        {next && <button type="button" className="button" onClick={onRead}>Read stage {stage + 1}</button>}
        {!view.interview && <Link className="button" href="/submissions">View submissions</Link>}
      </span>
    </div>
  );
}

/** The clock of a running interview, and the way to end it early. */
function InterviewTools({ interview, onEnd }: { interview: NonNullable<WorkspaceView['interview']>; onEnd: () => void }) {
  const [endsAt] = useState(() => Date.now() + interview.remainingMs);
  const [asking, setAsking] = useState(false);
  const [error, setError] = useState('');
  const giveUp = (): void => {
    void allSaved().then(() => api(`/interviews/${interview.number}/give-up`, { method: 'POST' })).then(onEnd, (e: Error) => setError(e.message));
  };
  return (
    <>
      <Clock endsAt={endsAt} onEnd={onEnd} />
      <button type="button" className="button" onClick={() => setAsking(true)}>Give up</button>
      {error && <span role="alert" className="error">{error}</span>}
      {asking && (
        <Ask title="Give up this interview?" confirm="Give up" onConfirm={giveUp} onClose={() => setAsking(false)}>
          <p>It ends now, with the stages that you have passed so far. You cannot do it again, but you can finish the problem without a time limit.</p>
        </Ask>
      )}
    </>
  );
}

function Workspace({ initial, onInterviewEnd }: { initial: WorkspaceView; onInterviewEnd: () => void }) {
  const { id } = initial;
  const [view, setView] = useState(initial);
  const [panel, setPanel] = useState<PanelTab>('desc');
  const [open, setOpen] = useState(() => openStages(initial));
  const [{ file, tabs }, setFiles] = useState(() => firstFiles(initial.files));
  const [target, setTarget] = useState<{ path: string; line: number } | null>(null);
  const [resultTab, setResultTab] = useState<ResultTab>('tests');
  const [run, setRun] = useState<RunState | null>(null);
  const [runId, setRunId] = useState(initial.run);
  const [starting, setStarting] = useState(false);
  const [left, setLeft] = useState(500);
  const [bottom, setBottom] = useState<number | null>(null);
  const [notes, setNotes] = useState(initial.notes);
  const [code, codeError] = useAutosave<Record<string, string>>((files, keepalive) => api(`/problems/${id}/code`, { method: 'PUT', json: { files }, keepalive }));
  const [noteSaver, notesError] = useAutosave<Notes>((change, keepalive) => api(`/problems/${id}/notes`, { method: 'PUT', json: change, keepalive }));
  useTitle(view.title);
  // The way back leads to the list that this problem is in.
  useEffect(() => { setLanguage(initial.language); }, [initial.language]);

  const busy = starting || (runId !== null && (run === null || run.step === 'running'));
  const start = async (kind: JobKind): Promise<void> => {
    if (busy) return;
    setStarting(true);
    setRun({ step: 'running', kind, stage: view.stage, steps: {} });
    setResultTab('tests');
    await allSaved();
    const files = code.take();
    try {
      setRunId((await api<{ id: string }>(`/problems/${id}/runs`, { method: 'POST', json: { kind, files: files ?? {} } })).id);
    } catch (error) {
      code.giveBack(files);
      setRunId(null);
      setRun({ step: 'error', kind, stage: view.stage, message: (error as Error).message });
    }
    setStarting(false);
  };

  useEffect(() => {
    if (!runId) return;
    const events = new EventSource(`/api/runs/${runId}/events`);
    events.onmessage = (event: MessageEvent<string>) => {
      const state = JSON.parse(event.data) as RunState;
      setRun(state);
      if (state.step === 'running') return;
      events.close();
      if (state.step === 'error') return;
      const { result } = state;
      setResultTab(firstTab(result));
      // The next stage, or the new best benchmark, comes from the server.
      if (state.kind === 'submit') {
        api<WorkspaceView>(`/problems/${id}`).then((next) => {
          if (initial.interview && !next.interview) return onInterviewEnd();
          setView(next);
          if (!result.passed) return;
          setOpen(openStages(next));
          if (next.stage !== state.stage) setPanel('desc');
        }, () => undefined);
      }
    };
    events.onerror = () => {
      if (events.readyState !== EventSource.CLOSED) return;
      setRun((r) => ({ step: 'error', kind: r?.kind ?? 'run', stage: r?.stage ?? 1, message: 'This run is no longer available, because QuantDevPrep was restarted.' }));
    };
    return () => events.close();
  }, [runId, id]);

  // Before the editor sees the keys, because it uses Ctrl+Enter itself.
  const startRef = useRef(start);
  useEffect(() => { startRef.current = start; });
  useEffect(() => {
    const key = (e: KeyboardEvent): void => {
      if (e.key !== 'Enter' || !(e.ctrlKey || e.metaKey) || e.altKey) return;
      e.preventDefault();
      e.stopPropagation();
      if (!e.repeat) void startRef.current(e.shiftKey ? 'submit' : 'run');
    };
    window.addEventListener('keydown', key, true);
    return () => window.removeEventListener('keydown', key, true);
  }, []);

  const openFile = (path: string): void => setFiles({ file: path, tabs: tabs.includes(path) ? tabs : [...tabs, path] });
  const openLine = (path: string, line: number): void => {
    if (!view.files.some((f) => f.path === path)) return;
    openFile(path);
    setTarget({ path, line });
  };
  const result = run?.step === 'done' ? run.result : null;
  const marks = useMemo(() => {
    const found: Record<string, number[]> = {};
    const add = (path: string, line: number): void => { if (path) (found[path] ??= []).push(line); };
    for (const d of result?.compile.diagnostics ?? []) if (d.kind === 'error') add(d.file, d.line);
    for (const s of Object.values(result?.sanitizers ?? {})) for (const r of s.reports) add(r.file, r.line);
    return found;
  }, [result]);
  const onEdit = useCallback((path: string, content: string) => code.change({ [path]: content }), [code]);
  const readOnly = view.files.find((f) => f.path === file)?.readOnly;
  const saveError = codeError || notesError;
  const height = bottom ?? (run ? 330 : 290);

  return (
    <>
      <header className="workspace-header">
        <div className="crumbs">{view.interview ? <Link href="/interview">Interview {view.interview.number}</Link> : <Link href="/problems">Problems</Link>}<span aria-hidden="true" className="faint">/</span><h1>{view.title}</h1></div>
        <span className="muted">{LANGUAGE_NAMES[view.language]}, {view.category}, {view.difficulty}</span>
        <div role="img" aria-label={`Stage progress: ${view.stagesPassed} of ${view.stages.length} passed`} className="stage-chips">
          {view.stages.map((_, i) => {
            const [label, icon, tone] = stageState(view, i + 1);
            return <span key={i} title={label} className={`${tone} ${label.toLowerCase()}`}>{i + 1}<Icon name={icon} size={12} /></span>;
          })}
        </div>
        {saveError && <span role="alert" className="error save-error" title={saveError}>Not saved, trying again: {saveError}</span>}
        <div className="page-actions">
          {initial.interview && <InterviewTools interview={initial.interview} onEnd={onInterviewEnd} />}
          <button type="button" className="button" disabled={busy} title="Run the visible tests" onClick={() => void start('run')}>Run <kbd>Ctrl+Enter</kbd></button>
          <button type="button" className="button primary" disabled={busy} title="Run all tests of this stage" onClick={() => void start('submit')}>Submit <kbd>Ctrl+Shift+Enter</kbd></button>
        </div>
      </header>
      <div className="columns">
        <section aria-label="Problem" className="problem-panel" style={{ width: left }}>
          <ProblemPanel
            view={view} tab={panel} onTab={setPanel} open={open} onToggle={(n) => setOpen({ ...open, [n]: !open[n] })}
            onHints={(hints) => setView((v) => ({ ...v, hints }))}
            notes={notes} onNotes={(next) => { setNotes(next); noteSaver.change(next); }}
          />
        </section>
        <Splitter axis="x" value={left} min={340} max={680} label="Resize problem panel, use left and right arrow keys" onChange={setLeft} />
        <div className="workspace-right">
          <section aria-label="Editor" className="editor">
            {view.mode === 'multi' && <FileTree files={view.files} current={file} onOpen={openFile} />}
            <div className="editor-main">
              <div className="file-tabs">
                {tabs.map((path) => (
                  <button key={path} type="button" title={path} aria-pressed={path === file} onClick={() => openFile(path)}>
                    {baseName(path)}{view.files.find((f) => f.path === path)?.readOnly && <Icon name="lock" size={13} tone="faint" />}
                  </button>
                ))}
                {readOnly && <span className="read-only">Read-only</span>}
              </div>
              <Editor language={view.language} files={view.files} path={file} marks={marks} target={target} onEdit={onEdit} />
            </div>
          </section>
          <Splitter axis="y" value={height} min={140} max={560} label="Resize results panel, use up and down arrow keys" onChange={setBottom} />
          <section aria-label="Results" className="results" style={{ height }}>
            {result?.passed && run?.kind === 'submit' && (
              <Banner view={view} stage={result.stage} onRead={() => { setPanel('desc'); setOpen({ ...open, [result.stage + 1]: true }); }} />
            )}
            <Results view={view} run={run} tab={resultTab} onTab={setResultTab} onOpen={openLine} />
          </section>
        </div>
      </div>
    </>
  );
}

export default function WorkspacePage({ id, onInterviewEnd }: { id: string; onInterviewEnd?: () => void }) {
  const [initial, setInitial] = useState<WorkspaceView | null>(null);
  const [error, setError] = useState('');
  useEffect(() => {
    let current = true;
    // Coming back quickly must not load code from before the last edit.
    void allSaved().then(() => api<WorkspaceView>(`/problems/${id}`)).then(
      (view) => { if (current) setInitial(view); }, (e: Error) => { if (current) setError(e.message); });
    return () => { current = false; };
  }, [id]);
  // The interview can end while its problem is loading.
  const ended = onInterviewEnd !== undefined && initial !== null && !initial.interview;
  useEffect(() => { if (ended) onInterviewEnd?.(); }, [ended]);
  // A running interview has its own address.
  if (initial?.interview && !onInterviewEnd) return <Redirect to={`/interview/${initial.interview.number}`} replace />;
  return (
    <div className="page">
      <Sidebar section={onInterviewEnd ? 'interview' : 'problems'} collapsed />
      <main>
        {error && <Message title="This problem cannot be shown"><p className="muted">{error}</p><Link className="button" href="/problems">Go to problems</Link></Message>}
        {initial && !ended && <Workspace initial={initial} onInterviewEnd={onInterviewEnd ?? (() => undefined)} />}
      </main>
    </div>
  );
}
