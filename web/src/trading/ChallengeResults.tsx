import { useState, type ReactNode } from 'react';
import type { ChallengeRunState, ChallengeView, PracticeResult, ScoredResult, ScoredRow, SetName, StepName } from '../../../server/api-types.ts';
import { amount, count, dateTime, points, seconds } from '../format.ts';
import { PythonNotice } from '../language.tsx';
import { Icon, StepList, Tabs, type TabItem } from '../ui.tsx';
import { CompilerTab, SanitizersTab } from '../workspace/Results.tsx';
import { LineChart, PointsBar } from './charts.tsx';

export type ResultTab = 'result' | 'output' | 'compiler' | 'sanitizers' | 'final';
export const KIND_NAMES: Record<SetName, string> = { practice: 'Practice', score: 'Score', final: 'Final' };
/** From this difference on, a strategy probably fits only the practice days. */
const FITS_TOO_CLOSELY = 25;

/** The only final run that has a result. */
export const finalRun = (view: ChallengeView): ScoredRow | undefined => view.history.find((r) => r.kind === 'final' && r.points !== null);

/** The tab with the reason why there are no points. */
export function firstTab(state: ChallengeRunState): ResultTab {
  if (state.step !== 'done') return 'result';
  return (state.kind === 'practice' ? !state.result.compile.ok : state.result.diagnostics.length > 0) ? 'compiler' : 'result';
}

/** Points, result and time: the same for every kind of run. */
function Points({ result: r, limit, children }: { result: Pick<ScoredResult, 'points' | 'result' | 'ms' | 'error'>; limit: number; children?: ReactNode }) {
  return (
    <div className="score">
      <div className="score-main">
        {r.points === null
          ? <p className="score-error"><Icon name="x" tone="error" /><span><strong>No points.</strong> {r.error.replace(/\.$/, '')}.</span></p>
          : <><div className="score-points"><strong>{points(r.points)}</strong><span>points</span>{children}</div><PointsBar points={r.points} /></>}
      </div>
      <dl className="score-facts">
        {r.result !== null && <div><dt>Average result</dt><dd>{amount(r.result)}</dd></div>}
        {r.ms !== null && <div><dt>Time</dt><dd>{seconds(r.ms)} of {limit} s</dd></div>}
      </dl>
    </div>
  );
}

function Days({ days }: { days: PracticeResult['days'] }) {
  const [chosen, setChosen] = useState(0);
  const names = [...new Set(days.flatMap((d) => d.details.map(([name]) => name)))];
  const columns = [days.map((d) => d.result), ...names.map((name) => days.map((d) => d.details.find(([n]) => n === name)?.[1] ?? null))];
  // Whole numbers stay whole, and all other columns have two decimals.
  const digits = columns.map((values) => (values.every((v) => v === null || Number.isInteger(v)) ? 0 : 2));
  return (
    <div className="days">
      <table className="table">
        <thead><tr><th scope="col">Day</th><th scope="col" className="right">Result</th>{names.map((name) => <th key={name} scope="col" className="right">{name}</th>)}</tr></thead>
        <tbody>
          {days.map((_, i) => (
            <tr key={i} className={i === chosen ? 'on' : ''} onClick={() => setChosen(i)}>
              <th scope="row"><button type="button" aria-pressed={i === chosen} aria-label={`Show the chart of day ${i + 1}`}>{i + 1}</button></th>
              {columns.map((values, c) => {
                const value = values[i] ?? null;
                return <td key={c} className="right">{value === null ? <span className="error">not a number</span> : amount(value, digits[c])}</td>;
              })}
            </tr>
          ))}
        </tbody>
      </table>
      <LineChart key={chosen} label={`Day ${chosen + 1}`} values={days[chosen]!.chart} />
    </div>
  );
}

function Practice({ result, limit }: { result: PracticeResult; limit: number }) {
  return (
    <>
      <Points result={result} limit={limit} />
      {result.error && result.days.length > 0 && <p className="result-note">{count(result.days.length, 'day was', 'days were')} finished before that. Points need all days.</p>}
      {result.days.length > 0 && <Days days={result.days} />}
    </>
  );
}

function Scored({ view, kind, result }: { view: ChallengeView; kind: 'score' | 'final'; result: ScoredResult }) {
  // The page loads the history before it shows a result, so this run is the first one there.
  const [, ...earlier] = view.history.filter((r) => r.kind === 'score' && r.points !== null).map((r) => r.points!);
  const best = kind === 'score' && result.points !== null && result.points > Math.max(0, ...earlier);
  const worse = result.points !== null && view.practicePoints !== null && view.practicePoints - result.points > FITS_TOO_CLOSELY;
  return (
    <>
      <Points result={result} limit={view.timeLimitSeconds}>{best && <span className="new-best"><Icon name="up" size={14} />New best score</span>}</Points>
      {worse && <p className="result-note"><Icon name="warn" tone="accent" />Your strategy may fit the practice days too closely.</p>}
      {result.points !== null && kind === 'score' && <p className="result-text">These days are different from the practice days, so their details are not shown.</p>}
    </>
  );
}

function Start({ view }: { view: ChallengeView }) {
  return (
    <div className="result-text">
      Not run yet. Practice shows every day in detail. Score uses other days and shows only the points.
      {!finalRun(view) && ' Final uses new days again, but you can do it only once.'}
    </div>
  );
}

function runInfo(run: ChallengeRunState | null, python: boolean): string {
  if (!run) return '';
  const kind = KIND_NAMES[run.kind];
  if (run.step === 'running') return `${kind} in progress`;
  if (run.step === 'error') return `${kind} could not finish`;
  const { ms, error } = run.result;
  if (ms === null) return `${kind}, ${python ? 'syntax error found' : 'build failed'}`;
  return error ? `${kind}, ended with an error` : `${kind}, finished in ${seconds(ms)}`;
}

export function ChallengeResults({ view, run, tab, onTab, onOpen }: {
  view: ChallengeView; run: ChallengeRunState | null; tab: ResultTab; onTab: (tab: ResultTab) => void; onOpen: (path: string, line: number) => void;
}) {
  const python = view.language === 'python';
  const practice = run?.step === 'done' && run.kind === 'practice' ? run.result : null;
  const scored = run?.step === 'done' && run.kind !== 'practice' ? run : null;
  const final = finalRun(view);
  const diagnostics = practice?.compile.diagnostics ?? scored?.result.diagnostics ?? [];
  const errors = diagnostics.filter((d) => d.kind === 'error').length;
  const warnings = diagnostics.length - errors;
  const reports = Object.values(practice?.sanitizers ?? {}).reduce((n, s) => n + s.reports.length, 0);
  const compiler: TabItem<ResultTab> = {
    id: 'compiler', label: python ? 'Syntax check' : 'Compiler',
    ...(errors > 0 ? { badge: count(errors, 'error'), tone: 'error' } : warnings > 0 ? { badge: count(warnings, 'warning'), tone: 'accent' } : {}),
  };
  // Score and final runs show only what they may.
  const items: TabItem<ResultTab>[] = [
    { id: 'result', label: 'Results' },
    ...(scored ? (errors > 0 ? [compiler] : []) : [
      { id: 'output' as const, label: 'Output' }, compiler,
      ...(python ? [] : [{ id: 'sanitizers' as const, label: 'Sanitizers', ...(reports > 0 ? { badge: count(reports, 'error'), tone: 'error' as const } : {}) }]),
    ]),
    ...(final ? [{ id: 'final' as const, label: 'Final', badge: points(final.points!) }] : []),
  ];
  const shown = items.some((i) => i.id === tab) ? tab : 'result';
  const names: StepName[] = run?.kind === 'practice' ? ['compile', 'tests', 'asan_ubsan'] : ['compile', 'tests'];
  // A new result starts with its first day.
  const [id, setId] = useState(0);
  const [last, setLast] = useState(run);
  if (last !== run) { setLast(run); setId(id + 1); }

  const content = (): ReactNode => {
    if (shown === 'final' && final) {
      return (
        <>
          <Points result={final} limit={view.timeLimitSeconds} />
          <p className="result-text">You did the final run on {dateTime(final.date)}. It is possible only once.</p>
        </>
      );
    }
    if (run?.step === 'running') {
      return <div className="run-steps"><StepList language={view.language} steps={run.steps} names={names} labels={{ tests: 'Simulated days', asan_ubsan: 'Day 1 with ASan and UBSan' }} /></div>;
    }
    if (run?.step === 'error') return <div className="result-text"><span className="error">{run.message}</span></div>;
    if (shown === 'compiler') return <CompilerTab python={python} result={practice ?? (scored && { compile: { ok: false, command: '', ms: 0, diagnostics } })} onOpen={onOpen} />;
    if (shown === 'sanitizers') return <SanitizersTab key={id} names={['asan', 'ubsan']} sanitizers={practice?.sanitizers} incomplete="Could not check day 1" />;
    if (shown === 'output') return practice?.output ? <pre className="strategy-output" tabIndex={0}>{practice.output}</pre> : <div className="result-text">{practice ? 'The strategy printed nothing.' : 'What your strategy prints in a practice run is shown here.'}</div>;
    if (practice) return <Practice key={id} result={practice} limit={view.timeLimitSeconds} />;
    if (scored) return <Scored view={view} kind={scored.kind} result={scored.result} />;
    return <Start view={view} />;
  };
  return (
    <>
      <div className="tabs result-tabs">
        <Tabs<ResultTab> value={shown} onChange={onTab} items={items} />
        <span role="status" className="label run-info">{runInfo(run, python)}</span>
      </div>
      <div className="scroll">
        {python && !run && <PythonNotice />}
        {content()}
      </div>
    </>
  );
}
