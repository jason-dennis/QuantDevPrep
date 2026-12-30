import { useId, useState } from 'react';
import { Link } from 'wouter';
import type { Language, ProblemList, ProblemRow, ProblemStatus } from '../../../server/api-types.ts';
import { useApi } from '../api.ts';
import { shortDate } from '../format.ts';
import { LANGUAGE_NAMES, LanguageSwitch, PythonNotice, useLanguage } from '../language.tsx';
import { Icon, Message, Page, type IconName, type Tone } from '../ui.tsx';

const STATUS: Record<ProblemStatus, [IconName, Tone]> = {
  'Not started': ['dash', 'muted'], 'In progress': ['right', 'accent'], Solved: ['check', 'ok'], Draft: ['edit', 'muted'],
};
const DIFFICULTIES: ProblemRow['difficulty'][] = ['Easy', 'Medium', 'Hard'];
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
        {p.upsolve && <span className="mark" title="Not all stages of this interview are passed yet">Upsolve</span>}
      </th>
      <td><span className={`difficulty ${p.difficulty.toLowerCase()}`}>{p.difficulty}</span></td>
      <td>
        <span className="progress">
          <span aria-hidden="true" className="segments">
            {Array.from({ length: p.stages }, (_, i) => <span key={i} className={i < p.stagesPassed ? 'on' : ''} />)}
          </span>
          <span className="muted">{p.stagesPassed}/{p.stages}</span>
        </span>
      </td>
      <td>
        <span className={`status ${tone}`}>{p.status !== 'Not started' && <Icon name={icon} size={14} />}{p.status}</span>
      </td>
      <td className="right muted">{p.lastAttempt && shortDate(p.lastAttempt)}</td>
    </tr>
  );
}

/** One category: its name, and a card with its problems from easy to hard. */
function Group({ name, all, rows }: { name: string; all: ProblemRow[]; rows: ProblemRow[] }) {
  const id = useId();
  const published = all.filter((p) => p.category === name && p.status !== 'Draft');
  const solved = published.filter((p) => p.status === 'Solved').length;
  const sorted = rows.filter((p) => p.category === name).sort((a, b) =>
    DIFFICULTIES.indexOf(a.difficulty) - DIFFICULTIES.indexOf(b.difficulty) || a.title.localeCompare(b.title, 'en'));
  if (sorted.length === 0) return null;
  return (
    <section aria-labelledby={id}>
      <header className="group-head">
        <h2 id={id} className="group-name">{name}</h2>
        {published.length > 0 && (
          <>
            <span aria-hidden="true" className="group-bar"><span style={{ width: `${(100 * solved) / published.length}%` }} /></span>
            <span className="muted">{solved} of {published.length} solved</span>
          </>
        )}
      </header>
      <div className="group-card">
        <table className="problems" aria-labelledby={id}>
          <colgroup><col /><col /><col /><col /><col /></colgroup>
          <thead className="hidden-text">
            <tr>
              <th scope="col">Title</th><th scope="col">Difficulty</th><th scope="col">Stages completed</th>
              <th scope="col">Status</th><th scope="col">Last attempt</th>
            </tr>
          </thead>
          <tbody>{sorted.map((p) => <Row key={`${p.status === 'Draft'}${p.id}`} problem={p} />)}</tbody>
        </table>
      </div>
    </section>
  );
}

export function ProblemsPage() {
  const { data, error } = useApi<ProblemList>('/problems');
  const language = useLanguage();
  // Each language keeps its own filters.
  const [allFilters, setAllFilters] = useState<Record<Language, typeof NO_FILTERS>>({ cpp: NO_FILTERS, python: NO_FILTERS });
  const filters = allFilters[language];
  const setFilters = (next: typeof NO_FILTERS): void => setAllFilters({ ...allFilters, [language]: next });
  const set = (change: Partial<typeof NO_FILTERS>): void => setFilters({ ...filters, ...change });

  const all = (data?.problems ?? []).filter((p) => p.language === language);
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
      note={<><LanguageSwitch />{data && <span className="label">{countText(all, rows.length)}</span>}</>}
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
          <div className="filter-selects">
            <select className="input" aria-label="Difficulty" value={filters.difficulty} onChange={(e) => set({ difficulty: e.target.value })}>
              <option value="All">Difficulty</option>
              {DIFFICULTIES.map((o) => <option key={o}>{o}</option>)}
            </select>
            <select className="input" aria-label="Status" value={filters.status} onChange={(e) => set({ status: e.target.value })}>
              <option value="All">Status</option>
              {Object.keys(STATUS).map((o) => <option key={o}>{o}</option>)}
            </select>
          </div>
        </div>
      )}
      <div className="scroll">
        {language === 'python' && <PythonNotice />}
        {data?.errors.map((text) => <p key={text} className="notice error"><Icon name="warn" tone="error" />{text}</p>)}
        {error && <Message title="The problems could not be loaded"><p className="muted">{error}</p></Message>}
        {rows.length > 0 && (
          <div className="groups">{categories.map((name) => <Group key={name} name={name} all={all} rows={rows} />)}</div>
        )}
        {all.length > 0 && rows.length === 0 && (
          <Message title="No problems match these filters">
            <p className="muted">Active filters: {active.join(', ')}.</p>
            <button type="button" className="button" onClick={() => setFilters(NO_FILTERS)}>Clear filters</button>
          </Message>
        )}
        {data && all.length === 0 && (
          <Message title={`No ${LANGUAGE_NAMES[language]} problems yet`} tall>
            <p className="muted">Import a problem zip with its stages, tests and starter files. It appears here once you publish it.</p>
            <Link className="button primary" href="/add">Add problem</Link>
          </Message>
        )}
      </div>
    </Page>
  );
}
