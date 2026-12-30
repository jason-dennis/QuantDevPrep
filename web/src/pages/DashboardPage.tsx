import type { ReactNode } from 'react';
import { Link } from 'wouter';
import type { ActivityRow, ChallengeList, Dashboard, Language, LastInterview, QuizList, SubmissionRow } from '../../../server/api-types.ts';
import { useApi } from '../api.ts';
import { count, dateTime, points, shortDate } from '../format.ts';
import { LANGUAGE_NAMES, LanguageSwitch, useLanguage } from '../language.tsx';
import { ResultStatus, testCount } from '../submissions.tsx';
import { Message, Page } from '../ui.tsx';

function Card({ title, children }: { title: string; children: ReactNode }) {
  return <section className="card"><h2>{title}</h2>{children}</section>;
}

function lastSubmission(last: SubmissionRow | null): string {
  if (!last) return 'No submissions yet';
  const tests = `${last.passed} of ${last.total} tests passed`;
  const result = !last.built ? last.result.toLowerCase()
    : last.result === 'Sanitizer error' ? `sanitizer error, ${tests}` : tests;
  return `Last submission ${dateTime(last.date)}, ${result}`;
}

function Continue({ data: { next, submissions }, language }: { data: Dashboard; language: Language }) {
  if (!next) {
    return (
      <div className="card-empty">
        <p>{submissions.length > 0 ? `No ${LANGUAGE_NAMES[language]} problem is in progress.` : `You have not started a ${LANGUAGE_NAMES[language]} problem yet.`} Pick one from the list and it will show up here.</p>
        <Link className="button primary" href="/problems">Choose a problem</Link>
      </div>
    );
  }
  return (
    <div className="continue">
      <div>
        <div className="continue-title">{next.title}</div>
        <div className="continue-stage">Stage {next.stage} of {next.stages}: {next.stageTitle}</div>
        <div className="label">{lastSubmission(next.last)}</div>
      </div>
      <Link className="button primary" href={`/problems/${next.id}`}>Continue</Link>
    </div>
  );
}

function Submissions({ rows }: { rows: SubmissionRow[] }) {
  if (rows.length === 0) return <p className="card-empty muted">Nothing submitted yet. Submit checks all tests of a stage and saves the result here.</p>;
  return (
    <>
      <table className="table recent">
        <thead>
          <tr>
            <th scope="col" className="right">#</th><th scope="col">Problem</th><th scope="col" className="right">Stage</th>
            <th scope="col" className="right">Date</th><th scope="col">Result</th><th scope="col" className="right">Tests</th>
          </tr>
        </thead>
        <tbody>
          {rows.map((r) => (
            <tr key={r.id}>
              <td className="right muted">{r.id}</td><th scope="row">{r.title}</th><td className="right">{r.stage}</td>
              <td className="right">{dateTime(r.date)}</td><td><ResultStatus row={r} /></td><td className="right">{testCount(r)}</td>
            </tr>
          ))}
        </tbody>
      </table>
      <Link className="card-link" href="/submissions">All submissions</Link>
    </>
  );
}

function Progress({ categories }: { categories: Dashboard['categories'] }) {
  const sum = (key: 'solved' | 'total'): number => categories.reduce((n, c) => n + c[key], 0);
  const total = sum('total');
  return (
    <>
      <div className="solved"><strong>{sum('solved')}</strong><span>of {total} {total === 1 ? 'problem' : 'problems'} solved</span></div>
      {categories.length > 0 && (
        <table className="table categories">
          <thead>
            <tr>
              <th scope="col">Category</th><th scope="col">Progress</th>
              <th scope="col" className="right">Solved</th><th scope="col" className="right">In progress</th>
            </tr>
          </thead>
          <tbody>
            {categories.map((c) => (
              <tr key={c.name}>
                <th scope="row" title={c.name}>{c.name}</th>
                <td>
                  <span role="img" aria-label={`${c.solved} of ${c.total} solved`} className={`category-bar ${c.total > 12 ? 'dense' : ''}`}>
                    {Array.from({ length: c.total }, (_, i) => <span key={i} className={i < c.solved ? 'on' : ''} />)}
                  </span>
                </td>
                <td className="right">{c.solved}/{c.total}</td><td className="right">{c.inProgress}</td>
              </tr>
            ))}
          </tbody>
        </table>
      )}
    </>
  );
}

function TradingScores({ language }: { language: Language }) {
  const { data, error } = useApi<ChallengeList>('/challenges');
  const rows = data?.challenges.filter((c) => c.language === language) ?? [];
  if (!error && rows.length === 0) return null;
  return (
    <Card title="Best trading scores">
      {error ? <p className="card-empty muted">{error}</p> : (
        <table className="table best-scores">
          <tbody>
            {rows.map((c) => (
              <tr key={c.id}>
                <th scope="row"><Link href={`/trading/${c.id}`}>{c.title}</Link></th>
                <td className="right">{c.bestScore === null ? <span className="muted">Not scored yet</span> : points(c.bestScore)}</td>
              </tr>
            ))}
          </tbody>
        </table>
      )}
    </Card>
  );
}

/** The quiz is the same for both languages. */
function Today() {
  const { data } = useApi<QuizList>('/drills/quiz');
  if (!data || data.all.total === 0) return null;
  const { due, new: fresh } = data.all;
  return (
    <Card title="Today">
      <div className="continue">
        <div>
          <div className="continue-title">{due > 0 ? `${count(due, 'quiz question')} due` : 'No quiz question is due'}</div>
          <div className="label">{fresh > 0 ? `${count(fresh, 'new question')} left` : 'No new questions left'}</div>
        </div>
        {(due > 0 || fresh > 0) && <Link className="button primary" href="/drills/quiz/all">Start the quiz</Link>}
      </div>
    </Card>
  );
}

function LastInterviews({ language }: { language: Language }) {
  const { data } = useApi<{ interviews: LastInterview[] }>(`/interviews/last?language=${language}`);
  if (!data) return null;
  return (
    <Card title="Last interviews">
      {data.interviews.length === 0 ? <p className="card-empty muted">Interviews that you have done will be listed here.</p> : (
        <table className="table best-scores">
          <tbody>
            {data.interviews.map((i) => (
              <tr key={i.number}>
                <th scope="row"><Link href={`/interview/${i.number}`}>Interview {i.number}</Link></th>
                <td className="right">{shortDate(i.date)}</td><td className="right">{i.stagesPassed} of {i.stages} stages passed</td>
              </tr>
            ))}
          </tbody>
        </table>
      )}
    </Card>
  );
}

function activityText({ kind, title, stage }: ActivityRow): string {
  if (kind === 'draft') return `Saved ${title} as a draft`;
  return kind === 'solved' ? `Solved ${title}` : `Passed stage ${stage} of ${title}`;
}

export function DashboardPage() {
  const language = useLanguage();
  return (
    <Page section="dashboard" title="Dashboard" note={<LanguageSwitch />}>
      {/* A new one for each language, so numbers of the other one are never shown. */}
      <Content key={language} language={language} />
    </Page>
  );
}

function Content({ language }: { language: Language }) {
  const { data, error } = useApi<Dashboard>(`/dashboard?language=${language}`);
  return (
    <div className="scroll dashboard">
      {error && <Message title="The dashboard could not be loaded"><p className="muted">{error}</p></Message>}
      {data && (
        <div className="dashboard-grid">
          <div>
            <Card title="Continue"><Continue data={data} language={language} /></Card>
            <Today />
            <Card title="Recent submissions"><Submissions rows={data.submissions} /></Card>
          </div>
          <div>
            <Card title="Progress"><Progress categories={data.categories} /></Card>
            <TradingScores language={language} />
            <LastInterviews language={language} />
            <Card title="Recent activity">
              {data.activity.length === 0
                ? <p className="card-empty muted">Passed stages and solved problems will be listed here.</p>
                : (
                  <div className="activity">
                    {data.activity.map((a) => <div key={a.id}><span>{shortDate(a.date)}</span><span>{activityText(a)}</span></div>)}
                  </div>
                )}
            </Card>
          </div>
        </div>
      )}
    </div>
  );
}
