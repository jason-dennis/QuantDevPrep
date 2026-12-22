import { useState, type ReactNode } from 'react';
import { Link, useLocation } from 'wouter';
import type { CodeFile, DraftReview, ReviewStage } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { count } from '../format.ts';
import { LANGUAGE_NAMES } from '../language.tsx';
import { Inline, Markdown } from '../markdown.tsx';
import { Icon, Message, Page, SANITIZER_LABELS, Tabs } from '../ui.tsx';

type Tab = 'stages' | 'files' | 'hints' | 'solution' | 'bench';

function Field({ label, children }: { label: string; children: ReactNode }) {
  return <div className="field"><span className="label">{label}</span>{children}</div>;
}

/** Shows one of a few fixed choices in the style of the design's buttons. */
function Choice({ options, value }: { options: string[]; value: string }) {
  return (
    <div className="choice">
      {options.map((o) => <span key={o} className={o === value ? 'on' : ''} aria-current={o === value || undefined}>{o}</span>)}
    </div>
  );
}

function Code({ label, text }: { label: string; text: string }) {
  return <pre className="code" tabIndex={0} aria-label={label}>{text}</pre>;
}

function Overview({ draft }: { draft: DraftReview }) {
  const { manifest: m } = draft;
  const checks = [
    ['ASan', 'Memory errors', m.checks.asan], ['UBSan', 'Undefined behaviour', m.checks.ubsan],
    ['TSan', 'Data races', m.checks.tsan], ['Benchmark', 'Latency, throughput', m.checks.benchmark],
  ] as const;
  return (
    <div className="review-side">
      <Field label="Title"><div className="value large">{m.title}</div></Field>
      {m.description && <Field label="Introduction"><div className="markdown boxed"><Markdown source={m.description} /></div></Field>}
      <Field label="Category"><div className="value">{m.category}</div></Field>
      <Field label="Language"><Choice options={Object.values(LANGUAGE_NAMES)} value={LANGUAGE_NAMES[m.language]} /></Field>
      <Field label="Difficulty"><Choice options={['Easy', 'Medium', 'Hard']} value={m.difficulty} /></Field>
      <Field label="Files"><Choice options={['Single file', 'Multi-file']} value={m.mode === 'single' ? 'Single file' : 'Multi-file'} /></Field>
      {m.language === 'cpp' && <div className="checks">
        <span className="label">Checks to run</span>
        {checks.map(([name, text, on]) => (
          <div key={name} className="check">
            <Icon name={on ? 'check' : 'dash'} tone={on ? 'accent' : 'faint'} />
            <span className={`check-name ${on ? '' : 'muted'}`}>{name}</span><span className="muted">{on ? text : 'Off'}</span>
          </div>
        ))}
      </div>}
    </div>
  );
}

function StagesTab({ stages, selected, onSelect }: { stages: ReviewStage[]; selected: number; onSelect: (i: number) => void }) {
  const stage = stages[selected]!;
  const [test, setTest] = useState(0);
  return (
    <div className="columns">
      <div className="picker">
        {stages.map((s, i) => (
          <button key={i} type="button" className="pick" aria-pressed={i === selected} onClick={() => { onSelect(i); setTest(0); }}>
            <span>{i + 1}. {s.title}</span><span className="label">{count(s.tests.length, 'test')}</span>
          </button>
        ))}
      </div>
      <div className="stage-review">
        <Field label="Stage title"><div className="value large">{stage.title}</div></Field>
        <div className="halves">
          <Field label="Description, Markdown"><pre className="code wrap description" tabIndex={0} aria-label="Description, Markdown">{stage.description}</pre></Field>
          <Field label="Preview"><div className="markdown boxed description"><Markdown source={stage.description} /></div></Field>
        </div>
        <h2>Tests for this stage</h2>
        <div className="halves">
          <div className="test-list">
            {stage.tests.map((t, i) => (
              <button key={i} type="button" aria-pressed={i === test} onClick={() => setTest(i)}>
                <span className="test-name">{t.name}</span><span className="label">{t.visible ? 'Visible' : 'Hidden'}</span>
              </button>
            ))}
          </div>
          <div className="test-code"><Code label="Test code" text={stage.tests[test]?.code ?? ''} /></div>
        </div>
      </div>
    </div>
  );
}

function FilesTab({ draft }: { draft: DraftReview }) {
  const groups = [
    { label: '', files: draft.starter.map((f) => ({ ...f, note: f.readOnly ? 'Read-only' : 'Editable' })) },
    { label: 'Support files', files: draft.support.map((f) => ({ ...f, path: `support/${f.path}`, note: draft.manifest.language === 'python' ? 'For tests' : 'For tests and benchmarks' })) },
  ].filter((g) => g.files.length > 0);
  const all = groups.flatMap((g) => g.files);
  const [path, setPath] = useState(all[0]!.path);
  const file = all.find((f) => f.path === path)!;
  return (
    <div className="columns">
      <div className="picker">
        {groups.map((group) => (
          <div key={group.label} className="picker">
            {group.label && <span className="label group">{group.label}</span>}
            {group.files.map((f) => (
              <button key={f.path} type="button" className="pick mono" aria-pressed={f.path === path} onClick={() => setPath(f.path)}>
                <span>{f.path}</span><span className="label">{f.note}</span>
              </button>
            ))}
          </div>
        ))}
      </div>
      <div className="file-review">
        <Field label="File name"><div className="value mono">{file.path}</div></Field>
        <Code label={file.path} text={file.content} />
      </div>
    </div>
  );
}

function SolutionTab({ files }: { files: CodeFile[] }) {
  const [index, setIndex] = useState(0);
  const file = files[index] ?? files[0]!;
  return (
    <>
      {files.length > 1 && (
        <div className="chips" role="group" aria-label="File">
          {files.map((f, i) => <button key={f.path} type="button" className="chip mono" aria-pressed={f === file} onClick={() => setIndex(i)}>{f.path}</button>)}
        </div>
      )}
      <Code label={file.path} text={file.content} />
    </>
  );
}

/** The hints, solution and benchmark tabs show one stage, so they need a way to change it. */
function StageBar({ stages, selected, onSelect, children }: {
  stages: ReviewStage[]; selected: number; onSelect: (i: number) => void; children: ReactNode;
}) {
  return (
    <div className="stage-bar">
      <p className="muted">{children}</p>
      {stages.length > 1 && (
        <div className="chips" role="group" aria-label="Stage">
          {stages.map((s, i) => (
            <button key={i} type="button" className="chip mono" title={s.title} aria-label={`Stage ${i + 1}`} aria-pressed={i === selected} onClick={() => onSelect(i)}>{i + 1}</button>
          ))}
        </div>
      )}
    </div>
  );
}

function Review({ draft }: { draft: DraftReview }) {
  const [tab, setTab] = useState<Tab>('stages');
  const [selected, setSelected] = useState(0);
  const { stages } = draft;
  const stage = stages[selected]!;
  const bar = (text: string) => <StageBar stages={stages} selected={selected} onSelect={setSelected}>{text}</StageBar>;
  return (
    <div className="columns">
      <Overview draft={draft} />
      <div className="review-main">
        <div className="tabs review-tabs">
          <Tabs<Tab>
            value={tab} onChange={setTab}
            items={[
              { id: 'stages', label: 'Stages', badge: String(stages.length) },
              { id: 'files', label: 'Starter files', badge: String(draft.starter.length) },
              { id: 'hints', label: 'Hints' },
              { id: 'solution', label: 'Model solution' },
              ...(stages.some((s) => s.bench !== null) ? [{ id: 'bench' as const, label: 'Benchmark' }] : []),
            ]}
          />
        </div>
        {tab === 'stages' && <StagesTab stages={stages} selected={selected} onSelect={setSelected} />}
        {tab === 'files' && <FilesTab draft={draft} />}
        {tab === 'hints' && (
          <div className="review-pane narrow">
            {bar(stage.hints.length > 0 ? `Hints for stage ${selected + 1}. They are revealed one at a time, in this order.` : `Stage ${selected + 1} has no hints.`)}
            {stage.hints.map((hint, i) => <div key={i} className="review-hint"><span>{i + 1}</span><div><Inline text={hint.trim()} /></div></div>)}
          </div>
        )}
        {tab === 'solution' && (
          <div className="review-pane">
            {bar(`Model solution for stage ${selected + 1}. It stays hidden in the workspace until you confirm that you want to see it.`)}
            <SolutionTab files={stage.solution} />
          </div>
        )}
        {tab === 'bench' && (
          <div className="review-pane">
            {bar(stage.bench !== null ? `Benchmark for stage ${selected + 1}. It runs on Submit, once every test of the stage passes.` : `Stage ${selected + 1} has no benchmark.`)}
            {stage.bench !== null && <Code label="Benchmark" text={stage.bench} />}
          </div>
        )}
      </div>
    </div>
  );
}

export function ReviewPage({ id }: { id: string }) {
  const { data: draft, error } = useApi<DraftReview>(`/drafts/${id}`);
  const [, navigate] = useLocation();
  const [asking, setAsking] = useState(false);
  const [busy, setBusy] = useState(false);
  const [failed, setFailed] = useState('');
  const act = async (path: string, method: string): Promise<void> => {
    setBusy(true);
    setFailed('');
    try {
      await api(path, { method });
      navigate('/problems');
    } catch (e) {
      setFailed((e as Error).message);
      setBusy(false);
    }
  };
  const status = draft && [
    draft.replacesPublished ? 'Draft, replaces the published version' : 'Draft, verified',
    draft.notChecked.length > 0 && `${draft.notChecked.map((n) => SANITIZER_LABELS[n]).join(' and ')} not fully checked on this computer`,
  ].filter(Boolean).join('. ');
  return (
    <Page
      section="add" title="Review problem" collapsed
      note={<span role="status" className={failed ? 'error' : 'muted'}>{failed || status}</span>}
      actions={draft && (asking ? (
        <>
          <span className="ask">Discard this draft?</span>
          <button type="button" className="button" disabled={busy} onClick={() => void act(`/drafts/${id}`, 'DELETE')}>Discard</button>
          <button type="button" className="button" disabled={busy} onClick={() => setAsking(false)}>Keep it</button>
        </>
      ) : (
        <>
          <button type="button" className="button" disabled={busy} onClick={() => setAsking(true)}>Discard draft</button>
          <button type="button" className="button primary" disabled={busy} onClick={() => void act(`/drafts/${id}/publish`, 'POST')}>Publish to my list</button>
        </>
      ))}
    >
      {error && <Message title="This draft cannot be shown"><p className="muted">{error}</p><Link className="button" href="/problems">Go to problems</Link></Message>}
      {draft && <Review draft={draft} />}
    </Page>
  );
}
