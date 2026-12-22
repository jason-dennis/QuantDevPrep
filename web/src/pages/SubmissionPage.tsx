import { useMemo, useState } from 'react';
import { Link } from 'wouter';
import type { CodeFile, Language, SanitizerName, SubmissionDetail, SubmissionRow } from '../../../server/api-types.ts';
import { useApi } from '../api.ts';
import { diffLines, foldUnchanged, toLines, type DiffLine } from '../diff.ts';
import { count, dateTime, latency, throughput } from '../format.ts';
import { LANGUAGE_NAMES } from '../language.tsx';
import { ResultStatus, testCount } from '../submissions.tsx';
import { Icon, Message, Page, SANITIZER_LABELS, Tabs } from '../ui.tsx';
import { useColoredLines } from '../workspace/ColoredCode.tsx';
import { sanitizerStatus, TEST_STATUS } from '../workspace/Results.tsx';

type Tab = 'code' | 'diff';

const contentOf = (files: CodeFile[], path: string): string => files.find((f) => f.path === path)?.content ?? '';

/** Code with line numbers: a whole file, or what changed since `before`. */
function CodeLines({ text, before, language }: { text: string; before?: string; language: Language }) {
  const [old, now] = useMemo(() => [toLines(before ?? ''), toLines(text)], [before, text]);
  const rows = useMemo(() => (before === undefined
    ? now.map((_, i): DiffLine => ({ sign: '', before: null, after: i + 1 })) : foldUnchanged(diffLines(old, now))), [before, old, now]);
  const oldColors = useColoredLines(old.join('\n'), language);
  const colors = useColoredLines(now.join('\n'), language);
  return (
    <div className="code-lines" tabIndex={0}>
      <div>
        {rows.map((row, i) => {
          if ('skipped' in row) return <div key={i} className="code-line skipped"><span /><span /><span /><code>{count(row.skipped, 'unchanged line')}</code></div>;
          const [lines, html, n] = row.after === null ? [old, oldColors, row.before!] : [now, colors, row.after];
          return (
            <div key={i} className={`code-line ${row.sign === '+' ? 'added' : row.sign === '-' ? 'removed' : ''}`}>
              <span>{row.before}</span><span>{row.after}</span><span>{row.sign}</span>
              {html ? <code dangerouslySetInnerHTML={{ __html: html[n - 1] ?? '' }} /> : <code>{lines[n - 1]}</code>}
            </div>
          );
        })}
      </div>
    </div>
  );
}

function FileBar({ paths, path, onPick, info }: { paths: string[]; path: string; onPick: (path: string) => void; info: string }) {
  return (
    <div className="file-bar">
      {paths.length > 1 ? (
        <div className="chips" role="group" aria-label="File">
          {paths.map((p) => <button key={p} type="button" className="chip mono" aria-pressed={p === path} onClick={() => onPick(p)}>{p}</button>)}
        </div>
      ) : <span>{path}</span>}
      <span className="file-info">{info}</span>
    </div>
  );
}

/** The file to show first is the one that was most likely edited. */
const pick = (paths: string[], wanted: string): string =>
  paths.includes(wanted) ? wanted : paths.find((p) => /\.(cpp|py)$/.test(p)) ?? paths[0] ?? '';

function SubmittedCode({ files, language, wanted, onPick }: { files: CodeFile[]; language: Language; wanted: string; onPick: (path: string) => void }) {
  const paths = files.map((f) => f.path);
  const path = pick(paths, wanted);
  const text = contentOf(files, path);
  return <><FileBar paths={paths} path={path} onPick={onPick} info={count(toLines(text).length, 'line')} /><CodeLines text={text} language={language} /></>;
}

function Diff({ files, since, wanted, onPick }: { files: CodeFile[]; since: SubmissionRow; wanted: string; onPick: (path: string) => void }) {
  const { data, error } = useApi<SubmissionDetail>(`/submissions/${since.id}`);
  if (error) return <div className="result-text error">{error}</div>;
  if (!data) return null;
  // Only files that differ, so nothing that changed is overlooked.
  const paths = [...new Set([...data.files, ...files].map((f) => f.path))].sort((a, b) => a.localeCompare(b, 'en'))
    .filter((p) => toLines(contentOf(data.files, p)).join('\n') !== toLines(contentOf(files, p)).join('\n'));
  if (paths.length === 0) return <div className="result-text">The code is the same as in #{since.id}.</div>;
  const path = pick(paths, wanted);
  const [before, now] = [contentOf(data.files, path), contentOf(files, path)];
  const lines = diffLines(toLines(before), toLines(now));
  const number = (sign: string): number => lines.filter((l) => l.sign === sign).length;
  return (
    <>
      <FileBar paths={paths} path={path} onPick={onPick} info={`${number('+')} added, ${number('-')} removed since #${since.id}`} />
      <CodeLines key={path} text={now} before={before} language={since.language} />
    </>
  );
}

function Fact({ name, value }: { name: string; value: string }) {
  return <div className="fact"><span>{name}</span><span>{value}</span></div>;
}

function ResultsPanel({ data }: { data: SubmissionDetail }) {
  const { reports, bench } = data;
  return (
    <aside aria-label="Results" className="submission-results">
      <h2>Results</h2>
      <Fact name="Tests passed" value={testCount(data)} />
      {data.errors.map((e, i) => (
        <div key={i} className="failed-test">
          <Icon name="x" size={13} tone="error" /><span className="error">Error</span><span>{e.file ? `${e.file}:${e.line} ` : ''}{e.message}</span>
        </div>
      ))}
      {data.failedTests.map((t) => {
        const [label, icon, tone] = TEST_STATUS[t.status];
        return <div key={t.name} className="failed-test"><Icon name={icon} size={13} tone={tone} /><span className={tone}>{label}</span><span>{t.name}</span></div>;
      })}
      {reports && <h2>Sanitizers</h2>}
      {reports && (Object.keys(SANITIZER_LABELS) as SanitizerName[]).map((name) => {
        const s = reports[name];
        const [label, icon, tone] = sanitizerStatus(s);
        const titles = [...new Set(s.reports.map((r) => r.title))].join(', ');
        return (
          <div key={name} className="sanitizer-fact">
            <Icon name={icon} size={14} tone={tone} /><span className="mono">{SANITIZER_LABELS[name]}</span><span className={tone}>{titles || label}</span>
          </div>
        );
      })}
      {bench && <BenchmarkFacts data={data} bench={bench} />}
    </aside>
  );
}

function BenchmarkFacts({ data, bench: { metrics, status, message } }: { data: SubmissionDetail; bench: NonNullable<SubmissionDetail['bench']> }) {
  return (
    <>
      <h2>Benchmark</h2>
      {metrics ? (
        <>
          <Fact name="p50 latency" value={latency(metrics.p50Ns)} /><Fact name="p99 latency" value={latency(metrics.p99Ns)} />
          <Fact name="Throughput" value={throughput(metrics.opsPerSecond)} />
        </>
      ) : (
        <p>
          {status === 'disabled' ? 'This stage has no benchmark.' : status === 'failed' ? `The benchmark failed: ${message}`
            : data.built && data.passed === data.total ? 'Not run. The benchmark needs clean sanitizers.' : 'Not run. The benchmark needs every test to pass.'}
        </p>
      )}
    </>
  );
}

/** `all` is the whole history, newest first. */
export default function SubmissionPage({ id, all }: { id: string; all: SubmissionRow[] }) {
  const current = all.find((r) => String(r.id) === id);
  const [tab, setTab] = useState<Tab>('code');
  const [file, setFile] = useState('');
  const back = <Link className="button" href="/submissions">All submissions</Link>;
  if (!current) {
    return (
      <Page section="submissions" title={`Submission #${id}`} before={back}>
        <Message title="This submission cannot be shown"><p className="muted">There is no submission with this number.</p></Message>
      </Page>
    );
  }
  const own = all.filter((r) => r.problemId === current.problemId);
  return (
    <Page
      section="submissions" title={`Submission #${id}`} before={back}
      note={<span className="muted">{current.title}, {LANGUAGE_NAMES[current.language]}, stage {current.stage}, {dateTime(current.date)}</span>}
      actions={<span className="mono"><ResultStatus row={current} size={16} /></span>}
    >
      <div className="columns">
        <nav aria-label={`Submissions of ${current.title}`} className="submission-rail">
          <div className="label">{current.title}</div>
          {own.map((r) => (
            <Link key={r.id} href={`/submissions/${r.id}`} aria-current={r === current ? 'page' : undefined}>
              <span className="rail-head"><span>#{r.id}, stage {r.stage}</span><span className="muted">{testCount(r)}</span></span>
              <ResultStatus row={r} size={13} />
            </Link>
          ))}
        </nav>
        <Submission key={id} current={current} others={own.filter((r) => r !== current)} tab={tab} onTab={setTab} file={file} onFile={setFile} />
      </div>
    </Page>
  );
}

function Submission({ current, others, tab, onTab, file, onFile }: {
  current: SubmissionRow; others: SubmissionRow[]; tab: Tab; onTab: (tab: Tab) => void; file: string; onFile: (path: string) => void;
}) {
  const { data, error } = useApi<SubmissionDetail>(`/submissions/${current.id}`);
  // Normally the one before. The first submission is compared with the next one.
  const [since, setSince] = useState(others.find((r) => r.id < current.id) ?? others.at(-1));
  return (
    <>
      <div className="submission-main">
        <div className="submission-tabs">
          <div><Tabs<Tab> value={tab} onChange={onTab} items={[{ id: 'code', label: 'Submitted code' }, { id: 'diff', label: 'Diff' }]} /></div>
          {tab === 'diff' && since && (
            <div role="group" aria-label="Compare with" className="compare">
              <span className="label">Compare with</span>
              <div>
                {others.map((r) => (
                  <button
                    key={r.id} type="button" className="chip mono" aria-pressed={r === since} onClick={() => setSince(r)}
                    ref={r === since ? (e) => e?.scrollIntoView({ block: 'nearest', inline: 'nearest' }) : undefined}
                  >#{r.id}</button>
                ))}
              </div>
            </div>
          )}
        </div>
        {error && <div className="result-text error">{error}</div>}
        {data && tab === 'code' && <SubmittedCode files={data.files} language={current.language} wanted={file} onPick={onFile} />}
        {data && tab === 'diff' && (since
          ? <Diff key={since.id} files={data.files} since={since} wanted={file} onPick={onFile} />
          : <div className="result-text">This is the only submission of this problem, so there is nothing to compare it with.</div>)}
      </div>
      {data && <ResultsPanel data={data} />}
    </>
  );
}
