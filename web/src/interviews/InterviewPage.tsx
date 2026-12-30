import { lazy, Suspense, useEffect, useState } from 'react';
import { Link } from 'wouter';
import type { InterviewResult, InterviewView } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { count, dateTime } from '../format.ts';
import { LANGUAGE_NAMES } from '../language.tsx';
import { Icon, Message, Page } from '../ui.tsx';
import { useAutosave } from '../workspace/autosave.ts';
import { AskStart } from './InterviewsPage.tsx';
import { refreshRunning } from './running.ts';

const WorkspacePage = lazy(() => import('../workspace/WorkspacePage.tsx'));
const ENDS: Record<InterviewResult['end'], string> = { solved: 'All stages passed', time: 'The time was over', gave_up: 'You gave up' };
const minutes = (ms: number): string => (ms < 60_000 ? 'less than 1 min' : `${Math.round(ms / 60_000)} min`);

function Reflection({ result }: { result: InterviewResult }) {
  const [text, setText] = useState(result.reflection);
  const [saver, error] = useAutosave<{ text: string }>((change, keepalive) => api(`/interviews/${result.number}/reflection`, { method: 'PUT', json: change, keepalive }));
  return (
    <label className="reflection">
      <h2>What would I do differently?</h2>
      <textarea className="text-area" rows={6} maxLength={50_000} value={text} onChange={(e) => { setText(e.target.value); saver.change({ text: e.target.value }); }} />
      <span role="status" className={error ? 'error' : 'muted'}>{error ? `Not saved, trying again: ${error}` : 'Saved automatically.'}</span>
    </label>
  );
}

function Result({ result: r }: { result: InterviewResult }) {
  return (
    <Page section="interview" title={`Interview ${r.number}`} note={<span className="label">{LANGUAGE_NAMES[r.language]}, {dateTime(r.date)}</span>}
      actions={<><Link className="button" href="/interview">All interviews</Link><Link className="button primary" href={`/problems/${r.problemId}`}>{r.stagesPassed < r.stages.length ? 'Finish the problem' : 'Open the problem'}</Link></>}>
      <div className="scroll">
        <div className="groups interview-result">
          {r.checking && <p role="status" className="notice"><Icon name="spin" tone="accent" />A submission from before the end is still being tested. It counts.</p>}
          <section className="group-card">
            <div className="score">
              <div className="score-main">
                <div className="score-points"><strong>{r.stagesPassed} of {r.stages.length}</strong><span>stages passed in time</span></div>
              </div>
              <dl className="score-facts">
                <div><dt>End</dt><dd>{ENDS[r.end]}</dd></div>
                <div><dt>Time</dt><dd>{minutes(r.usedMs)} of {r.minutes}</dd></div>
              </dl>
            </div>
            <table className="table interview-stages">
              <thead><tr><th scope="col">Stage</th><th scope="col">In time</th><th scope="col" className="right">Time</th><th scope="col" className="right">Submissions</th></tr></thead>
              <tbody>
                {r.stages.map((s, i) => (
                  <tr key={i}>
                    <th scope="row">{i + 1}. {s.title ?? <span className="muted">Not reached</span>}</th>
                    <td><span className={`status ${s.passed ? 'ok' : 'muted'}`}><Icon name={s.passed ? 'check' : 'dash'} size={14} />{s.passed ? 'Passed' : 'Not passed'}</span></td>
                    <td className="right">{s.ms === null ? '–' : minutes(s.ms)}</td><td className="right">{s.submissions}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </section>
          <p className="intro">
            {r.title} is now a normal problem in the group “Interview”, with hints and the solution. Your code is kept.
            {r.stagesPassed < r.stages.length && ' It is marked with “Upsolve” until all its stages are passed. This result does not change any more.'}
          </p>
          <Reflection result={r} />
        </div>
      </div>
    </Page>
  );
}

export function InterviewPage({ number }: { number: string }) {
  const { data, error, reload } = useApi<InterviewView>(`/interviews/${number}`);
  const [asking, setAsking] = useState(false);
  const [failed, setFailed] = useState('');
  const checking = data?.state === 'done' && data.result.checking;
  useEffect(() => {
    if (!checking) return;
    const timer = setInterval(reload, 1500);
    return () => clearInterval(timer);
  }, [checking, reload]);
  const changed = (): void => { void refreshRunning().then(reload); };

  if (data?.state === 'running') return <Suspense><WorkspacePage key={data.problemId} id={data.problemId} onInterviewEnd={changed} /></Suspense>;
  if (data?.state === 'done') return <Result result={data.result} />;
  return (
    <Page section="interview" title={data ? `Interview ${number}` : 'Interview'}>
      {error && <Message title="This interview cannot be shown"><p className="muted">{error}</p><Link className="button" href="/interview">All interviews</Link></Message>}
      {data && (
        <Message title={`${LANGUAGE_NAMES[data.card.language]}, ${count(data.card.minutes, 'minute')}, ${count(data.card.stages, 'stage')}`} tall>
          <p className="muted">You see the problem after the start.</p>
          {failed && <p role="alert" className="error">{failed}</p>}
          <div className="buttons">
            <button type="button" className="button primary" onClick={() => setAsking(true)}>Start</button>
            <Link className="button" href="/interview">All interviews</Link>
          </div>
        </Message>
      )}
      {asking && <AskStart number={Number(number)} onClose={() => setAsking(false)} onStarted={(message) => { setFailed(message); if (!message) reload(); }} />}
    </Page>
  );
}
