import { useState } from 'react';
import type { BenchBest, FinishedRun, RunFailure, RunState, RunTest, SanitizerName, SanitizerResult, StepName, WorkspaceView } from '../../../server/api-types.ts';
import { count, latency, throughput } from '../format.ts';
import { PythonNotice } from '../language.tsx';
import { Icon, SANITIZER_LABELS, StepList, Tabs, type IconName, type Tone } from '../ui.tsx';

export type ResultTab = 'tests' | 'compiler' | 'sanitizers' | 'benchmark';

/** The tab with the reason why a run did not pass. */
export function firstTab(result: FinishedRun): ResultTab {
  if (!result.compile.ok) return 'compiler';
  if (result.tests.some((t) => t.status !== 'passed')) return 'tests';
  return Object.values(result.sanitizers ?? {}).some((s) => s.status === 'errors' || s.status === 'incomplete') ? 'sanitizers' : 'tests';
}

export const TEST_STATUS: Record<RunTest['status'], [string, IconName, Tone]> = {
  passed: ['Passed', 'check', 'ok'], failed: ['Failed', 'x', 'error'], crashed: ['Stopped', 'x', 'error'],
  timeout: ['Stopped', 'x', 'error'], not_run: ['Not run', 'dash', 'muted'],
};

/** A table of values. `other` marks the cells that differ from it. */
function Values({ title, columns, rows, other }: { title: string; columns: string[]; rows: string[][]; other?: string[][] }) {
  return (
    <div className="values">
      <span className="label">{title}</span>
      <table>
        {columns.length > 0 && <thead><tr>{columns.map((c, i) => <th key={i} scope="col">{c}</th>)}</tr></thead>}
        <tbody>
          {rows.map((row, i) => (
            <tr key={i}>{row.map((cell, j) => {
              const wrong = other !== undefined && other[i]?.[j] !== cell;
              return <td key={j} className={wrong ? 'wrong' : ''}>{wrong ? '≠ ' : ''}{cell}</td>;
            })}</tr>
          ))}
          {rows.length === 0 && <tr><td className="muted" colSpan={Math.max(1, columns.length)}>no rows</td></tr>}
        </tbody>
      </table>
    </div>
  );
}

function Failure({ failure: f, showLine }: { failure: RunFailure; showLine: boolean }) {
  const at = showLine ? `, line ${f.line}` : '';
  if (f.table) {
    return (
      <div className="failure">
        <Values title={`Expected${at}`} columns={f.table.columns} rows={f.table.expected} />
        <Values title="Actual" columns={f.table.columns} rows={f.table.actual} other={f.table.expected} />
      </div>
    );
  }
  if (f.expected !== undefined) {
    return (
      <div className="failure">
        <Values title={`Expected${at}`} columns={[]} rows={[[f.expected]]} />
        <Values title="Actual" columns={[]} rows={[[f.actual ?? '']]} other={[[f.expected]]} />
      </div>
    );
  }
  return <div className="values"><span className="label">Check failed{at}</span>{f.expression && <pre>{f.expression}</pre>}</div>;
}

function TestDetails({ test }: { test: RunTest }) {
  return (
    <div className="test-details">
      {test.message && <p className="error">{test.message}</p>}
      {test.hidden
        ? <div className="values"><span className="label">Hidden test</span><span className="muted">Its code is not shown.</span></div>
        : <div className="values"><span className="label">Test{test.failures.length > 0 ? `, line ${test.failures[0]!.line}` : ''}</span><pre>{test.source}</pre></div>}
      {test.failures.length > 0 && <div className="failures">{test.failures.map((f, i) => <Failure key={i} failure={f} showLine={!test.hidden && test.failures.length > 1} />)}</div>}
      {test.output && <div className="values test-output"><span className="label">Output</span><pre>{test.output}</pre></div>}
    </div>
  );
}

function testsMessage(view: WorkspaceView, kind: 'run' | 'submit' | null, result: FinishedRun | null): string {
  const visible = view.visibleTests.length;
  const submitChecks = `Submit checks all ${count(view.totalTests, 'test')} of the stage.`;
  if (!result) return `Not run yet. Run checks ${visible === 1 ? 'the visible test' : `these ${visible} visible tests`}. ${submitChecks}`;
  if (!result.compile.ok) return view.language === 'python' ? 'No tests were run because of a syntax error.' : 'No tests were run because the build failed.';
  const total = result.tests.length;
  const number = (...status: RunTest['status'][]): number => result.tests.filter((t) => status.includes(t.status)).length;
  const passed = number('passed');
  if (passed === total) {
    if (kind === 'submit') return `${total} of ${total} passed.`;
    return `${total === 1 ? 'The visible test' : `All ${total} visible tests`} passed. ${submitChecks}`;
  }
  const failed = number('failed'), stopped = number('crashed', 'timeout'), skipped = number('not_run');
  return [
    failed && `${failed} failed`, stopped && `${stopped} stopped`, skipped && `${skipped} not run`, `${passed} passed`,
    count(total, kind === 'submit' ? 'test' : 'visible test'),
  ].filter(Boolean).join(', ') + '.';
}

function TestsTab({ view, kind, result }: { view: WorkspaceView; kind: 'run' | 'submit' | null; result: FinishedRun | null }) {
  const waiting = (name: string): RunTest => ({ name, hidden: false, status: 'not_run', ms: null, message: '', failures: [], source: '', output: '' });
  const bad = (t: RunTest): boolean => ['failed', 'crashed', 'timeout'].includes(t.status);
  const all = result?.compile.ok ? result.tests : view.visibleTests.map(waiting);
  const tests = [...all.filter(bad), ...all.filter((t) => !bad(t))];
  const [open, setOpen] = useState<Record<string, boolean>>(() => (tests[0] && bad(tests[0]) ? { [tests[0].name]: true } : {}));
  return (
    <>
      <div className="result-note">{testsMessage(view, kind, result)}</div>
      {tests.map((test) => {
        const [label, icon, tone] = TEST_STATUS[test.status];
        const row = (
          <>
            <Icon name={icon} tone={tone} /><span className={`test-status ${tone}`}>{label}</span><span className="test-title">{test.name}</span>
            <span className="muted">{test.ms === null ? '' : test.ms < 0.01 ? '<0.01 ms' : `${test.ms.toFixed(2)} ms`}</span>
          </>
        );
        return (
          <div key={test.name} className="result-item">
            {bad(test) ? (
              <button type="button" className="test-row" aria-expanded={!!open[test.name]} onClick={() => setOpen({ ...open, [test.name]: !open[test.name] })}>
                {row}<Icon name={open[test.name] ? 'down' : 'right'} size={14} tone="muted" />
              </button>
            ) : <div className="test-row flat">{row}</div>}
            {open[test.name] && bad(test) && <TestDetails test={test} />}
          </div>
        );
      })}
    </>
  );
}

export function CompilerTab({ python, result, onOpen }: { python: boolean; result: Pick<FinishedRun, 'compile'> | null; onOpen: (path: string, line: number) => void }) {
  if (!result) return <div className="result-text">{python ? 'Nothing checked yet.' : 'Nothing compiled yet.'}</div>;
  const { diagnostics, command } = result.compile;
  if (diagnostics.length === 0) return <div className="result-text">{python ? 'No syntax errors. Checked with' : 'No errors or warnings. Built with'} {command}.</div>;
  return diagnostics.map((d, i) => {
    const tone = d.kind === 'error' ? 'error' : 'accent';
    return (
      <div key={i} className="diagnostic">
        <div>
          <Icon name={d.kind === 'error' ? 'x' : 'warn'} tone={tone} /><span className={tone}>{d.kind}</span>
          {d.file && <button type="button" className="code-link" title="Open in editor" onClick={() => onOpen(d.file, d.line)}>{d.file}:{d.line}:{d.column}</button>}
          <span className="diagnostic-text">{d.message}</span>
        </div>
        {d.detail && <pre>{d.detail}</pre>}
      </div>
    );
  });
}

const SANITIZER_TEXT: Record<SanitizerName, string> = { asan: 'Memory errors and leaks', ubsan: 'Undefined behaviour', tsan: 'Data races' };

export function sanitizerStatus({ status, reports }: SanitizerResult): [string, IconName, Tone] {
  switch (status) {
    case 'clean': return ['No errors', 'check', 'ok'];
    case 'errors': return [`${count(reports.length, 'error')}: ${[...new Set(reports.map((r) => r.title))].join(', ')}`, 'x', 'error'];
    case 'incomplete': return ['Could not check every test', 'x', 'error'];
    case 'partial': return ['No errors, but not every test could be checked', 'dash', 'muted'];
    case 'unavailable': return ['Not available', 'dash', 'muted'];
    case 'disabled': return ['Not enabled for this problem', 'dash', 'muted'];
    default: return ['Not run', 'dash', 'muted'];
  }
}

/** `incomplete` says what could not be checked. */
export function SanitizersTab({ sanitizers, names = Object.keys(SANITIZER_LABELS) as SanitizerName[], incomplete }: {
  sanitizers: Partial<Record<SanitizerName, SanitizerResult>> | undefined; names?: SanitizerName[]; incomplete?: string;
}) {
  const results = names.map((name) => ({ name, s: sanitizers?.[name] ?? { status: 'not_run' as const, reports: [], message: '' } }));
  const report = (s: SanitizerResult): string => [
    s.status === 'incomplete' || s.status === 'partial' || s.reports.length > 0 ? s.message : '',
    ...s.reports.map((r) => `${r.text}\n\nSeen in: ${r.tests.join(', ')}`),
  ].filter(Boolean).join('\n\n');
  const [open, setOpen] = useState<SanitizerName | null>(results.find(({ s }) => report(s))?.name ?? null);
  return results.map(({ name, s }) => {
    const [label, icon, tone] = sanitizerStatus(s);
    const text = report(s);
    return (
      <div key={name} className="result-item">
        <button type="button" className="sanitizer-row" disabled={!text} aria-expanded={text ? open === name : undefined} onClick={() => setOpen(open === name ? null : name)}>
          <Icon name={icon} tone={tone} /><span className="sanitizer-name">{SANITIZER_LABELS[name]}</span><span className="sanitizer-text">{SANITIZER_TEXT[name]}</span>
          <span className={`sanitizer-status ${tone}`}>{s.status === 'incomplete' && incomplete ? incomplete : label}</span>{text && <Icon name={open === name ? 'down' : 'right'} size={14} tone="muted" />}
        </button>
        {open === name && text && <pre className="sanitizer-report">{text}</pre>}
      </div>
    );
  });
}

function Change({ now, best, lowerIsBetter }: { now: number; best: number | undefined; lowerIsBetter: boolean }) {
  if (best === undefined) return <span className="muted">–</span>;
  const percent = Math.abs((now - best) / best) * 100;
  if (percent < 0.05) return <span className="muted">no change</span>;
  const lower = now < best;
  const better = lower === lowerIsBetter;
  return (
    <span className={`change ${better ? 'ok' : 'error'}`}>
      <Icon name={lower ? 'lower' : 'up'} size={14} />{percent.toFixed(1)}% {lower ? 'lower' : 'higher'}, {better ? 'better' : 'worse'}
    </span>
  );
}

const summary = (b: BenchBest): string => `submission #${b.submission}: p50 ${latency(b.p50Ns)}, p99 ${latency(b.p99Ns)}, ${throughput(b.opsPerSecond)}`;

function BenchmarkTab({ view, result }: { view: WorkspaceView; result: FinishedRun | null }) {
  const m = result?.bench?.metrics;
  if (!m) {
    // A result can be from the stage before the current one.
    const none = result ? result.bench?.status === 'disabled' : !view.hasBench;
    return (
      <div className="result-text">
        {none ? 'This stage has no benchmark.' : <>
          {result?.bench?.status === 'failed' && <p className="error">The benchmark failed: {result.bench.message}</p>}
          The benchmark runs on Submit, once every test of the stage passes.{view.best && ` Your best so far is ${summary(view.best)}.`}
        </>}
      </div>
    );
  }
  const best = result.previousBest;
  const rows = [
    ['p50 latency', latency, m.p50Ns, best?.p50Ns, true], ['p99 latency', latency, m.p99Ns, best?.p99Ns, true],
    ['Throughput', throughput, m.opsPerSecond, best?.opsPerSecond, false],
  ] as const;
  return (
    <div className="benchmark">
      <div className="muted">{m.description.trim().replace(/\.$/, '')}. {best ? `The previous best is submission #${best.submission}.` : 'There is no earlier result to compare with.'}</div>
      <table className="table">
        <thead><tr><th scope="col">Metric</th><th scope="col" className="right">This run</th><th scope="col" className="right">Previous best</th><th scope="col" className="right">Change</th></tr></thead>
        <tbody>
          {rows.map(([name, format, now, before, lowerIsBetter]) => (
            <tr key={name}>
              <th scope="row">{name}</th><td className="right">{format(now)}</td><td className="right muted">{before === undefined ? '–' : format(before)}</td>
              <td className="right"><Change now={now} best={before} lowerIsBetter={lowerIsBetter} /></td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function badges(result: FinishedRun | null): Partial<Record<ResultTab, { badge: string; tone: Tone }>> {
  if (!result) return {};
  const errors = result.compile.diagnostics.filter((d) => d.kind === 'error').length;
  const warnings = result.compile.diagnostics.length - errors;
  const compiler = errors > 0 ? { badge: count(errors, 'error'), tone: 'error' as const } : warnings > 0 ? { badge: count(warnings, 'warning'), tone: 'accent' as const } : undefined;
  if (!result.compile.ok) return compiler ? { compiler } : {};
  const passed = result.tests.filter((t) => t.status === 'passed').length;
  const all = Object.values(result.sanitizers ?? {});
  const found = all.reduce((n, s) => n + s.reports.length, 0);
  const enabled = all.filter((s) => s.status !== 'disabled');
  const sanitizers = found > 0 ? { badge: count(found, 'error'), tone: 'error' as const }
    : enabled.some((s) => s.status === 'incomplete') ? { badge: 'incomplete', tone: 'error' as const }
      : enabled.length > 0 && enabled.every((s) => s.status === 'clean') ? { badge: 'clean', tone: 'ok' as const } : undefined;
  return {
    tests: { badge: `${passed}/${result.tests.length} passed`, tone: passed === result.tests.length ? 'ok' : 'error' },
    ...(compiler ? { compiler } : {}), ...(sanitizers ? { sanitizers } : {}),
  };
}

function runInfo(run: RunState | null, python: boolean): string {
  if (!run) return '';
  const kind = run.kind === 'run' ? 'Run' : 'Submit';
  if (run.step === 'running') return `${kind} in progress`;
  if (run.step === 'error') return `${kind} could not finish`;
  const { compile, ms } = run.result;
  return compile.ok ? `${kind}, finished in ${(ms / 1000).toFixed(1)} s` : `${kind}, ${python ? 'syntax error found' : 'build failed'} after ${(compile.ms / 1000).toFixed(1)} s`;
}

export function Results({ view, run, tab, onTab, onOpen }: {
  view: WorkspaceView; run: RunState | null; tab: ResultTab; onTab: (tab: ResultTab) => void; onOpen: (path: string, line: number) => void;
}) {
  const python = view.language === 'python';
  const result = run?.step === 'done' ? run.result : null;
  const running = run?.step === 'running';
  const found = badges(result);
  const names: StepName[] = run?.kind === 'submit' ? ['compile', 'tests', 'asan_ubsan', 'tsan', 'bench'] : ['compile', 'tests'];
  // A new result starts with its own first test or report open.
  const [id, setId] = useState(0);
  const [last, setLast] = useState(result);
  if (last !== result) { setLast(result); setId(id + 1); }
  return (
    <>
      <div className="tabs result-tabs">
        <Tabs<ResultTab>
          value={tab} onChange={onTab}
          items={(python ? [['tests', 'Tests'], ['compiler', 'Syntax check']] as const
            : [['tests', 'Tests'], ['compiler', 'Compiler'], ['sanitizers', 'Sanitizers'], ['benchmark', 'Benchmark']] as const)
            .map(([name, label]) => ({ id: name, label, ...found[name] }))}
        />
        <span role="status" className="label run-info">{runInfo(run, python)}</span>
      </div>
      <div className="scroll">
        {python && !run && <PythonNotice />}
        {running ? <div className="run-steps"><StepList language={view.language} steps={run.steps} names={names} labels={run.kind === 'run' ? { tests: 'Visible tests' } : {}} /></div>
          : run?.step === 'error' ? <div className="result-text"><span className="error">{run.message}</span></div>
            : tab === 'tests' ? <TestsTab key={id} view={view} kind={run?.kind ?? null} result={result} />
              : tab === 'compiler' ? <CompilerTab python={python} result={result} onOpen={onOpen} />
                : tab === 'sanitizers' ? <SanitizersTab key={id} sanitizers={result?.sanitizers} />
                  : <BenchmarkTab view={view} result={result} />}
      </div>
    </>
  );
}
