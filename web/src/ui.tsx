import { useEffect, useRef, useState, type ReactNode } from 'react';
import { Link } from 'wouter';
import type { Language, ProgressEvent, SanitizerName, StepName } from '../../server/api-types.ts';
import { useTitle } from './api.ts';
import { setTheme, useTheme } from './theme.ts';

const ICONS = {
  check: 'M3 8.5l3.2 3.2L13 4.8',
  x: 'M4 4l8 8M12 4l-8 8',
  lock: 'M4 7.5h8v6H4zM5.5 7.5V5a2.5 2.5 0 0 1 5 0v2.5',
  dash: 'M4 8h8',
  down: 'M4 6l4 4 4-4',
  right: 'M6 4l4 4-4 4',
  left: 'M10 4L6 8l4 4',
  warn: 'M8 2.5l6 11H2zM8 6.5v3.2M8 11.6v.1',
  up: 'M8 13V3M4 7l4-4 4 4',
  lower: 'M8 3v10M4 9l4 4 4-4',
  plus: 'M8 3v10M3 8h10',
  edit: 'M3 13l.6-2.8L11 2.8l2.2 2.2-7.4 7.4zM9.5 4.3l2.2 2.2',
  spin: 'M8 2a6 6 0 1 1-6 6',
  dashboard: 'M2.5 2.5h4.5v5H2.5zM9 2.5h4.5v3H9zM9 7.5h4.5v6H9zM2.5 9.5H7v4H2.5z',
  list: 'M2.5 4h1M2.5 8h1M2.5 12h1M6 4h7.5M6 8h7.5M6 12h7.5',
  chart: 'M2.5 2.5v11h11M5 10.5l2.5-3.5 2.2 1.8 3.8-5.3',
  clock: 'M8 2.5a5.5 5.5 0 1 1 0 11a5.5 5.5 0 0 1 0-11M8 5v3.2l2.2 1.3',
  cards: 'M5 2.5h8.5V11M2.5 5H11v8.5H2.5zM5 9.2l1.4 1.4 2.4-2.8',
  history: 'M8 2.5a5.5 5.5 0 1 1-5.2 3.6M2.5 2.8v3.4h3.4M8 5v3.3l2.2 1.4',
  panel: 'M2.5 3h11v10h-11zM6 3v10',
  sun: 'M8 5.2a2.8 2.8 0 1 1 0 5.6a2.8 2.8 0 0 1 0-5.6M8 1.5v1.2M8 13.3v1.2M1.5 8h1.2M13.3 8h1.2M3.4 3.4l.9.9M11.7 11.7l.9.9M12.6 3.4l-.9.9M4.3 11.7l-.9.9',
  moon: 'M13.2 9.6A5.6 5.6 0 0 1 6.4 2.8a5.6 5.6 0 1 0 6.8 6.8z',
};
export type IconName = keyof typeof ICONS;
export type Tone = 'ok' | 'error' | 'accent' | 'muted' | 'faint';

export function Icon({ name, size = 16, tone }: { name: IconName; size?: number; tone?: Tone }) {
  return (
    <svg aria-hidden="true" width={size} height={size} viewBox="0 0 16 16" className={`icon ${tone ?? ''} ${name === 'spin' ? 'spin' : ''}`}>
      <path d={ICONS[name]} />
    </svg>
  );
}

export const SANITIZER_LABELS: Record<SanitizerName, string> = { asan: 'ASan', ubsan: 'UBSan', tsan: 'TSan' };

export type Section = 'dashboard' | 'problems' | 'trading' | 'interview' | 'drills' | 'submissions' | 'add';
const SECTIONS: { id: Section; label: string; href: string; icon: IconName }[] = [
  { id: 'dashboard', label: 'Dashboard', href: '/dashboard', icon: 'dashboard' },
  { id: 'problems', label: 'Problems', href: '/problems', icon: 'list' },
  { id: 'trading', label: 'Trading', href: '/trading', icon: 'chart' },
  { id: 'interview', label: 'Interview', href: '/interview', icon: 'clock' },
  { id: 'drills', label: 'Drills', href: '/drills/quiz', icon: 'cards' },
  { id: 'submissions', label: 'Submissions', href: '/submissions', icon: 'history' },
  { id: 'add', label: 'Add problem', href: '/add', icon: 'plus' },
];

export function Sidebar({ section, collapsed }: { section: Section | null; collapsed: boolean }) {
  const [open, setOpen] = useState(!collapsed);
  const other = useTheme() === 'dark' ? 'light' : 'dark';
  const tip = open ? 'Collapse sidebar' : 'Expand sidebar';
  return (
    <nav aria-label="Main" className={`sidebar ${open ? '' : 'collapsed'}`}>
      <div className="sidebar-name" title="QuantDevPrep">{open ? 'QuantDevPrep' : 'QD'}</div>
      <div className="sidebar-links">
        {SECTIONS.map(({ id, label, href, icon }) => (
          <Link key={id} href={href} title={label} aria-label={label} aria-current={id === section ? 'page' : undefined}>
            <Icon name={icon} size={18} />{open && <span>{label}</span>}
          </Link>
        ))}
      </div>
      <div className="sidebar-toggles">
        <button type="button" className="sidebar-toggle" aria-label={`Use the ${other} theme`} title={`Use the ${other} theme`} onClick={() => setTheme(other)}>
          <Icon name={other === 'light' ? 'sun' : 'moon'} size={18} />{open && <span>{other === 'light' ? 'Light theme' : 'Dark theme'}</span>}
        </button>
        <button type="button" className="sidebar-toggle" aria-label={tip} title={tip} onClick={() => setOpen(!open)}>
          <Icon name="panel" size={18} />{open && <span>Collapse</span>}
        </button>
      </div>
    </nav>
  );
}

interface PageProps {
  section: Section | null;
  title: string;
  collapsed?: boolean;
  /** In front of the title. */
  before?: ReactNode;
  /** Small text next to the title. */
  note?: ReactNode;
  actions?: ReactNode;
  children: ReactNode;
}

export function Page({ section, title, collapsed = false, before, note, actions, children }: PageProps) {
  useTitle(title);
  return (
    <div className="page">
      <Sidebar section={section} collapsed={collapsed} />
      <main>
        <header className="page-header">
          {before}<h1>{title}</h1>{note}
          {actions && <div className="page-actions">{actions}</div>}
        </header>
        {children}
      </main>
    </div>
  );
}

/** A centred message for empty lists and errors. */
export function Message({ title, children, tall = false }: { title: string; children?: ReactNode; tall?: boolean }) {
  return <div className={`message ${tall ? 'tall' : ''}`}><h2>{title}</h2>{children}</div>;
}

/** A question in front of the page. Escape and the second button close it. */
export function Ask({ title, confirm, onConfirm, onClose, children }: {
  title: string; confirm: string; onConfirm: () => void; onClose: () => void; children: ReactNode;
}) {
  const dialog = useRef<HTMLDialogElement>(null);
  useEffect(() => { if (!dialog.current!.open) dialog.current!.showModal(); }, []);
  return (
    <dialog ref={dialog} className="ask-dialog" aria-label={title} onClose={onClose}>
      <h2>{title}</h2>
      {children}
      <div className="buttons">
        <button type="button" className="button primary" onClick={() => { onClose(); onConfirm(); }}>{confirm}</button>
        <button type="button" className="button" onClick={onClose}>Cancel</button>
      </div>
    </dialog>
  );
}

export interface TabItem<T extends string> {
  id: T;
  label: string;
  badge?: string;
  tone?: Tone;
}

export function Tabs<T extends string>({ items, value, onChange }: { items: TabItem<T>[]; value: T; onChange: (id: T) => void }) {
  return items.map(({ id, label, badge, tone = 'muted' }) => (
    <button key={id} type="button" className="tab" aria-pressed={id === value} onClick={() => onChange(id)}>
      <span>{label}</span>{badge && <span className={`tab-badge ${tone}`}>{badge}</span>}
    </button>
  ));
}

const STEP_LABELS: Record<StepName, string> = {
  compile: 'Compile', tests: 'All stage tests', asan_ubsan: 'ASan and UBSan', tsan: 'TSan', bench: 'Benchmark',
};

/** The steps of a running job. Python has no steps for sanitizers and a benchmark. */
export function StepList({ language, steps, labels: other = {}, names = Object.keys(STEP_LABELS) as StepName[] }: {
  language: Language; steps: Partial<Record<StepName, ProgressEvent>>; labels?: Partial<Record<StepName, string>>; names?: StepName[];
}) {
  const python = language === 'python';
  const labels = python ? { compile: 'Syntax check', ...other } : other;
  return names.filter((name) => !python || name === 'compile' || name === 'tests').map((name) => {
    const step = steps[name];
    const [icon, tone]: [IconName, Tone] =
      step?.state === 'done' ? ['check', 'ok'] : step?.state === 'failed' ? ['x', 'error']
        : step?.state === 'active' ? ['spin', 'accent'] : ['dash', 'faint'];
    const count = step?.total ? `${step.done} of ${step.total}` : '';
    return (
      <div key={name} className={`step ${step && step.state !== 'skipped' ? '' : 'muted'}`}>
        <Icon name={icon} tone={tone} />
        <span className="step-name">{labels[name] ?? STEP_LABELS[name]}</span>
        <span className="muted">{!step ? 'Waiting' : step.note || count || (step.state === 'active' ? 'Running' : '')}</span>
      </div>
    );
  });
}
