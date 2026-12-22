// The parts of a submission that several pages show.
import type { SanitizerName, SubmissionRow } from '../../server/api-types.ts';
import { count } from './format.ts';
import { Icon, SANITIZER_LABELS, type IconName, type Tone } from './ui.tsx';

export const testCount = (s: SubmissionRow): string => (s.built ? `${s.passed}/${s.total}` : '–');

export function ResultStatus({ row, size = 14 }: { row: SubmissionRow; size?: number }) {
  const ok = row.result === 'Passed';
  return <span className={`status ${ok ? 'ok' : 'error'}`}><Icon name={ok ? 'check' : 'x'} size={size} />{row.result}</span>;
}

type Sanitizers = NonNullable<SubmissionRow['sanitizers']>;

function sanitizerSummary(sanitizers: Sanitizers): [string, IconName, Tone] {
  const all = Object.entries(sanitizers) as [SanitizerName, Sanitizers[SanitizerName]][];
  const having = (status: string) => all.filter(([, s]) => s.status === status);
  const names = (list: typeof all): string => list.map(([name]) => SANITIZER_LABELS[name]).join(', ');
  const errors = having('errors'), incomplete = having('incomplete'), missing = having('unavailable'), partial = having('partial');
  if (errors.length > 0) return [`${names(errors)}: ${count(errors.reduce((n, [, s]) => n + s.errors, 0), 'error')}`, 'x', 'error'];
  if (incomplete.length > 0) return [`${names(incomplete)}: incomplete`, 'x', 'error'];
  if (having('not_run').length > 0) return ['Not run', 'dash', 'muted'];
  if (missing.length > 0) return [`${names(missing)} not available`, 'dash', 'muted'];
  if (partial.length > 0) return [`${names(partial)} partly checked`, 'dash', 'muted'];
  return having('clean').length > 0 ? ['Clean', 'check', 'ok'] : ['Not enabled', 'dash', 'muted'];
}

export function SanitizerSummary({ row }: { row: SubmissionRow }) {
  if (!row.sanitizers) return null;
  const [text, icon, tone] = sanitizerSummary(row.sanitizers);
  return <span className={`status ${tone}`}><Icon name={icon} size={14} />{text}</span>;
}
