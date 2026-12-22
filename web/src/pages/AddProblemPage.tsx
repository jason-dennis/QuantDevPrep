import { useEffect, useRef, useState, type DragEvent, type ReactNode } from 'react';
import { Link, useLocation, useSearch } from 'wouter';
import type { CompilerStatus, ImportState } from '../../../server/api-types.ts';
import { api } from '../api.ts';
import { count } from '../format.ts';
import { Icon, Page, SANITIZER_LABELS, StepList } from '../ui.tsx';

const MAX_MB = 20;

/** Follows one import. The server sends the current state first, so reloading works. */
function useImport(id: string | null): { state: ImportState | null; lost: boolean } {
  const [result, setResult] = useState<{ id: string | null; state: ImportState | null; lost: boolean }>({ id, state: null, lost: false });
  useEffect(() => {
    if (!id) return;
    const events = new EventSource(`/api/imports/${encodeURIComponent(id)}/events`);
    events.onmessage = (event: MessageEvent<string>) => {
      const state = JSON.parse(event.data) as ImportState;
      setResult({ id, state, lost: false });
      if (['invalid', 'failed', 'ready', 'cancelled', 'error'].includes(state.step)) events.close();
    };
    events.onerror = () => {
      if (events.readyState === EventSource.CLOSED) setResult({ id, state: null, lost: true });
    };
    return () => events.close();
  }, [id]);
  return result.id === id ? result : { state: null, lost: false };
}

function useCompiler(): CompilerStatus | null {
  const [status, setStatus] = useState<CompilerStatus | null>(null);
  useEffect(() => {
    if (status && status.state !== 'searching') return;
    let current = true;
    const timer = setTimeout(() => {
      api<CompilerStatus>('/compiler').then((s) => { if (current) setStatus(s); }, () => undefined);
    }, status ? 1000 : 0);
    return () => { current = false; clearTimeout(timer); };
  }, [status]);
  return status;
}

function DropZone({ onFile, onError }: { onFile: (file: File) => void; onError: (message: string) => void }) {
  const [over, setOver] = useState(false);
  const input = useRef<HTMLInputElement>(null);
  const take = (files: FileList | null): void => {
    const file = files?.[0];
    if (!file) return;
    if (files.length > 1 || !/\.zip$/i.test(file.name)) onError('Choose one .zip file.');
    else if (file.size > MAX_MB * 1024 * 1024) onError(`The zip is larger than ${MAX_MB} MB.`);
    else onFile(file);
  };
  const drop = (event: DragEvent): void => {
    event.preventDefault();
    setOver(false);
    take(event.dataTransfer.files);
  };
  return (
    <div
      className={`drop-zone ${over ? 'over' : ''}`}
      onDragOver={(e) => { e.preventDefault(); setOver(true); }}
      onDragLeave={(e) => { if (!e.currentTarget.contains(e.relatedTarget as Node | null)) setOver(false); }}
      onDrop={drop}
    >
      <h2>Drop a problem zip here</h2>
      <p className="muted">One .zip file with a problem.json, up to {MAX_MB} MB. The format is described in docs/problem-format.md, and for Python in docs/python-problems.md.</p>
      <button type="button" className="button" onClick={() => input.current?.click()}>Choose file</button>
      <input
        ref={input} type="file" accept=".zip,application/zip" hidden aria-label="Problem zip"
        onChange={(e) => { take(e.target.files); e.target.value = ''; }}
      />
    </div>
  );
}

function Panel({ tone = '', children }: { tone?: 'ok' | 'error' | ''; children: ReactNode }) {
  return <section role="status" className={`panel ${tone}`}>{children}</section>;
}

function Result({ state, decide }: { state: ImportState; decide: (answer: 'replace' | 'cancel') => void }) {
  switch (state.step) {
    case 'checking':
      return <Panel><h2><Icon name="spin" tone="accent" />Checking the zip</h2><p className="muted">No code is run in this step.</p></Panel>;
    case 'invalid':
      return (
        <Panel tone="error">
          <h2><Icon name="x" tone="error" />Invalid zip: {count(state.issues.length, 'problem')} found</h2>
          <p className="muted">Nothing was imported and no code was run. Fix these and import the zip again.</p>
          <ul className="issues">
            {state.issues.map((issue, i) => (
              <li key={i}><span className="issue-path">{issue.path || 'The zip file'}</span><span>{issue.message}</span></li>
            ))}
          </ul>
        </Panel>
      );
    case 'exists': {
      const both = state.published !== null && state.draft !== null;
      return (
        <Panel>
          <h2>Replace “{state.published ?? state.draft}”?</h2>
          <p>
            The id <code className="inline-code">{state.id}</code> already belongs to a {state.published === null ? 'draft' : `${state.bundled ? 'bundled' : 'published'} problem${both ? ' and a draft' : ''}`}.
            {' '}{state.published !== null
              ? `${state.bundled ? 'After you publish the new version, the app uses it instead of the bundled one.' : 'The published problem changes only when you publish the new version.'}${both ? ' The draft is replaced as soon as the new version is verified.' : ''} Your submissions, notes and code in progress are kept.`
              : 'The draft is replaced as soon as the new version is verified.'}
          </p>
          <div className="buttons">
            <button type="button" className="button primary" onClick={() => decide('replace')}>Replace</button>
            <button type="button" className="button" onClick={() => decide('cancel')}>Cancel</button>
          </div>
        </Panel>
      );
    }
    case 'verifying': {
      const current = state.progress?.stage ?? 1;
      return (
        <Panel>
          <h2><Icon name="spin" tone="accent" />Verifying the solution of “{state.title}”</h2>
          <p className="muted">{state.language === 'python' ? 'Every stage runs with its model solution and has to pass all of its tests.' : 'Every stage is built with its model solution and has to pass all of its tests and checks.'}</p>
          <div className="verify-stages">
            {state.stageTitles.map((title, i) => {
              const n = i + 1;
              return (
                <div key={n}>
                  <div className={`verify-stage ${n > current ? 'muted' : ''}`}>
                    <Icon name={n < current ? 'check' : n === current ? 'right' : 'dash'} tone={n < current ? 'ok' : n === current ? 'accent' : 'faint'} />
                    {n}. {title}
                  </div>
                  {n === current && <div className="verify-steps"><StepList language={state.language} steps={state.progress?.steps ?? {}} /></div>}
                </div>
              );
            })}
          </div>
        </Panel>
      );
    }
    case 'failed':
      return (
        <Panel tone="error">
          <h2><Icon name="x" tone="error" />Verification failed in stage {state.failure.stage}: {state.failure.stageTitle}</h2>
          <p>{state.failure.reason}</p>
          <pre className="output" tabIndex={0} aria-label="Output">{state.failure.output}</pre>
          <p className="muted">“{state.title}” cannot be published. Fix the problem and import the zip again.</p>
        </Panel>
      );
    case 'ready':
      return (
        <Panel tone="ok">
          <h2><Icon name="check" tone="ok" />“{state.title}” is ready to publish</h2>
          <p>Every stage passes with its model solution. The problem is saved as a draft until you publish it.</p>
          {state.notChecked.length > 0 && (
            <p className="notice"><Icon name="warn" tone="accent" />
              Not fully checked, because of this computer’s compiler: {state.notChecked.map((n) => SANITIZER_LABELS[n]).join(', ')}.
            </p>
          )}
          <div className="buttons"><Link className="button primary" href={`/drafts/${state.id}`}>Review and publish</Link></div>
        </Panel>
      );
    case 'cancelled':
      return <Panel><h2>Import cancelled</h2><p className="muted">Nothing was changed.</p></Panel>;
    case 'error':
      return <Panel tone="error"><h2><Icon name="x" tone="error" />The import could not finish</h2><p>{state.message}</p></Panel>;
  }
}

export function AddProblemPage() {
  const [, navigate] = useLocation();
  const id = new URLSearchParams(useSearch()).get('import');
  const { state, lost } = useImport(id);
  const [uploading, setUploading] = useState('');
  const [error, setError] = useState('');
  const compiler = useCompiler();

  // A file dropped next to the drop zone must not replace the page.
  useEffect(() => {
    const ignore = (event: Event): void => event.preventDefault();
    window.addEventListener('dragover', ignore);
    window.addEventListener('drop', ignore);
    return () => { window.removeEventListener('dragover', ignore); window.removeEventListener('drop', ignore); };
  }, []);

  const upload = async (file: File): Promise<void> => {
    setError('');
    setUploading(file.name);
    try {
      const started = await api<{ id: string }>('/imports', { method: 'POST', body: file, headers: { 'Content-Type': 'application/zip' } });
      navigate(`/add?import=${started.id}`);
    } catch (e) {
      setError((e as Error).message);
    } finally {
      setUploading('');
    }
  };
  const decide = (answer: 'replace' | 'cancel'): void => {
    api(`/imports/${id}/decide`, { method: 'POST', json: { answer } }).catch((e: Error) => setError(e.message));
  };

  const loading = id !== null && !state && !lost;
  const busy = uploading !== '' || loading || (state !== null && ['checking', 'exists', 'verifying'].includes(state.step));
  return (
    <Page section="add" title="Add problem" collapsed>
      <div className="scroll">
        <div className="add-problem">
          {compiler?.state === 'missing' && (
            <Panel tone="error"><h2><Icon name="warn" tone="error" />No C++ compiler</h2><p>{compiler.message} Then start QuantDevPrep again. Python problems do not need it.</p></Panel>
          )}
          {!busy && <DropZone onFile={(file) => void upload(file)} onError={setError} />}
          <p className="notice"><Icon name="warn" tone="accent" />Importing runs the code in the zip on your computer, without a sandbox. Only import zips you trust.</p>
          {error && <Panel tone="error"><h2><Icon name="x" tone="error" />{error}</h2></Panel>}
          {uploading ? <Panel><h2><Icon name="spin" tone="accent" />Reading {uploading}</h2></Panel>
            : !error && state && <Result state={state} decide={decide} />}
          {lost && !error && !uploading && (
            <Panel><h2>This import is no longer available</h2><p className="muted">QuantDevPrep was restarted. Import the zip again, or look for a draft in the problem list.</p></Panel>
          )}
        </div>
      </div>
    </Page>
  );
}
