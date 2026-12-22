import { useState } from 'react';
import { Link } from 'wouter';
import type { ProblemList, ProblemRow, ProblemStatus } from '../../../server/api-types.ts';
import { useApi } from '../api.ts';
import { shortDate } from '../format.ts';
import { Icon, Message, Page, type IconName, type Tone } from '../ui.tsx';

const STATUS: Record<ProblemStatus, [IconName, Tone]> = {
  'Not started': ['dash', 'muted'], 'In progress': ['right', 'accent'], Solved: ['check', 'ok'], Draft: ['edit', 'muted'],
};
const NO_FILTERS = { query: '', category: '', difficulty: 'All', status: 'All' };

function countText(all: ProblemRow[], shown: number): string {
  const drafts = all.filter((p) => p.status === 'Draft').length;
  const published = all.length - drafts;
  if (shown !== all.length) return `${shown} of ${all.length} shown`;
  return `${published} ${published === 1 ? 'problem' : 'problems'}${drafts > 0 ? `, ${drafts} ${drafts === 1 ? 'draft' : 'drafts'}` : ''}`;
}

function Row({ problem: p }: { problem: ProblemRow }) {
  const [icon, tone] = STATUS[p.status];
  return (
    <tr>
      <th scope="row" className="problem-title">
        <Link href={p.status === 'Draft' ? `/drafts/${p.id}` : `/problems/${p.id}`}>{p.title}</Link>
      </th>
      <td className="muted">{p.category}</td>
      <td>{p.difficulty}</td>
      <td>
        <span className="progress">
          <span className="progress-text">{p.stagesPassed}/{p.stages}</span>
          <span aria-hidden="true" className="segments">
            {Array.from({ length: p.stages }, (_, i) => <span key={i} className={i < p.stagesPassed ? 'on' : ''} />)}
          </span>
        </span>
      </td>
      <td><span className={`status ${tone}`}><Icon name={icon} size={14} />{p.status}</span></td>
      <td className="right">{p.lastAttempt ? shortDate(p.lastAttempt) : '–'}</td>
    </tr>
  );
}

export function ProblemsPage() {
  const { data, error } = useApi<ProblemList>('/problems');
  const [filters, setFilters] = useState(NO_FILTERS);
  const set = (change: Partial<typeof NO_FILTERS>): void => setFilters({ ...filters, ...change });

  const all = data?.problems ?? [];
  const categories = [...new Set(all.map((p) => p.category))].sort((a, b) => a.localeCompare(b, 'en'));
  const query = filters.query.trim().toLowerCase();
  const rows = all.filter((p) =>
    p.title.toLowerCase().includes(query) && (!filters.category || p.category === filters.category) &&
    (filters.difficulty === 'All' || p.difficulty === filters.difficulty) &&
    (filters.status === 'All' || p.status === filters.status));
  const active = [
    query && `title contains “${filters.query.trim()}”`, filters.category,
    filters.difficulty !== 'All' && filters.difficulty, filters.status !== 'All' && filters.status,
  ].filter(Boolean);

  return (
    <Page
      section="problems" title="Problems"
      note={data && <span className="label">{countText(all, rows.length)}</span>}
      actions={<Link className="button primary" href="/add">Add problem</Link>}
    >
      {all.length > 0 && (
        <div className="filters">
          <input
            type="search" className="input" aria-label="Search problems" placeholder="Search titles"
            value={filters.query} onChange={(e) => set({ query: e.target.value })}
          />
          <div role="group" aria-label="Category" className="chips">
            {['', ...categories].map((name) => (
              <button key={name} type="button" className="chip" aria-pressed={filters.category === name} onClick={() => set({ category: name })}>
                {name || 'All'}
              </button>
            ))}
          </div>
          <label className="filter">
            <span className="label">Difficulty</span>
            <select className="input" value={filters.difficulty} onChange={(e) => set({ difficulty: e.target.value })}>
              {['All', 'Easy', 'Medium', 'Hard'].map((o) => <option key={o}>{o}</option>)}
            </select>
          </label>
          <label className="filter">
            <span className="label">Status</span>
            <select className="input" value={filters.status} onChange={(e) => set({ status: e.target.value })}>
              {['All', ...Object.keys(STATUS)].map((o) => <option key={o}>{o}</option>)}
            </select>
          </label>
        </div>
      )}
      <div className="scroll">
        {data?.errors.map((text) => <p key={text} className="notice error"><Icon name="warn" tone="error" />{text}</p>)}
        {error && <Message title="The problems could not be loaded"><p className="muted">{error}</p></Message>}
        {rows.length > 0 && (
          <table className="table problems">
            <thead>
              <tr>
                <th scope="col">Title</th><th scope="col">Category</th><th scope="col">Difficulty</th>
                <th scope="col">Stages completed</th><th scope="col">Status</th><th scope="col" className="right">Last attempt</th>
              </tr>
            </thead>
            <tbody>{rows.map((p) => <Row key={`${p.status === 'Draft'}${p.id}`} problem={p} />)}</tbody>
          </table>
        )}
        {all.length > 0 && rows.length === 0 && (
          <Message title="No problems match these filters">
            <p className="muted">Active filters: {active.join(', ')}.</p>
            <button type="button" className="button" onClick={() => setFilters(NO_FILTERS)}>Clear filters</button>
          </Message>
        )}
        {data && all.length === 0 && (
          <Message title="No problems yet" tall>
            <p className="muted">Import a problem zip with its stages, tests and starter files. It appears here once you publish it.</p>
            <Link className="button primary" href="/add">Add problem</Link>
          </Message>
        )}
      </div>
    </Page>
  );
}
