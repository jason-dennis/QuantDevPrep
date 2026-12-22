import { lazy, Suspense, useState } from 'react';
import { Link } from 'wouter';
import type { SubmissionRow } from '../../../server/api-types.ts';
import { useApi } from '../api.ts';
import { count, dateTime, nanoseconds } from '../format.ts';
import { LANGUAGE_NAMES } from '../language.tsx';
import { ResultStatus, SanitizerSummary, testCount } from '../submissions.tsx';
import { Message, Page } from '../ui.tsx';

// It uses the colours of the editor, which is large.
const SubmissionPage = lazy(() => import('./SubmissionPage.tsx'));

function List({ rows }: { rows: SubmissionRow[] }) {
  return (
    <table className="table submissions">
      <thead>
        <tr>
          <th scope="col" className="right">#</th><th scope="col">Problem</th><th scope="col">Language</th><th scope="col" className="right">Stage</th>
          <th scope="col" className="right">Date</th><th scope="col">Result</th><th scope="col" className="right">Tests</th>
          <th scope="col">Sanitizers</th><th scope="col" className="right">p50, ns</th><th scope="col" className="right">p99, ns</th>
        </tr>
      </thead>
      <tbody>
        {rows.map((r) => (
          <tr key={r.id}>
            <td className="right"><Link href={`/submissions/${r.id}`} aria-label={`Open submission ${r.id}`}>{r.id}</Link></td>
            <th scope="row">{r.title}</th><td>{LANGUAGE_NAMES[r.language]}</td><td className="right">{r.stage}</td><td className="right">{dateTime(r.date)}</td>
            <td><ResultStatus row={r} /></td><td className="right">{testCount(r)}</td><td><SanitizerSummary row={r} /></td>
            {/* Python has no benchmark, which is not the same as one that did not run. */}
            {[r.p50Ns, r.p99Ns].map((ns, i) => <td key={i} className="right">{ns !== null ? nanoseconds(ns) : r.language === 'cpp' && '–'}</td>)}
          </tr>
        ))}
      </tbody>
    </table>
  );
}

/** The history, and one submission of it. One component, so that the filter stays when a submission is closed. */
export function SubmissionsPage({ id }: { id?: string | undefined }) {
  const { data, error } = useApi<SubmissionRow[]>('/submissions');
  const [problem, setProblem] = useState('');
  if (id !== undefined && data) return <Suspense><SubmissionPage id={id} all={data} /></Suspense>;

  // The newest title of every problem.
  const titles = new Map((data ?? []).toReversed().map((r) => [r.problemId, r.title]));
  const rows = (data ?? []).filter((r) => !problem || r.problemId === problem);
  return (
    <Page
      section="submissions" title="Submissions"
      note={data && <span className="label">{count(rows.length, 'submission')}</span>}
      actions={data && data.length > 0 && (
        <label className="filter">
          <span className="label">Problem</span>
          <select className="input" value={problem} onChange={(e) => setProblem(e.target.value)}>
            <option value="">All problems</option>
            {[...titles].sort((a, b) => a[1].localeCompare(b[1], 'en')).map(([key, title]) => <option key={key} value={key}>{title}</option>)}
          </select>
        </label>
      )}
    >
      <div className="scroll">
        {error && <Message title="The submissions could not be loaded"><p className="muted">{error}</p></Message>}
        {rows.length > 0 && <List rows={rows} />}
        {data?.length === 0 && (
          <Message title="No submissions yet" tall><p className="muted">Submit checks all tests of a stage and saves the result here.</p></Message>
        )}
      </div>
    </Page>
  );
}
