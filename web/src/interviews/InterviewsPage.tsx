import { useState } from 'react';
import { Link, useLocation } from 'wouter';
import type { InterviewCard, InterviewList } from '../../../server/api-types.ts';
import { api, useApi } from '../api.ts';
import { count, shortDate } from '../format.ts';
import { LANGUAGE_NAMES, LanguageSwitch, PythonNotice, useLanguage } from '../language.tsx';
import { Ask, Icon, Message, Page } from '../ui.tsx';
import { refreshRunning, useRunning } from './running.ts';

/** Asks, starts the time, and opens the interview. */
export function AskStart({ number, surprise = false, onClose, onStarted }: {
  number: number; surprise?: boolean; onClose: () => void; onStarted: (error: string) => void;
}) {
  const start = (): void => {
    api(`/interviews/${number}/start`, { method: 'POST' }).then(() => refreshRunning()).then(() => onStarted(''), (e: Error) => onStarted(e.message));
  };
  return (
    <Ask title={surprise ? 'Start a surprise interview?' : `Start interview ${number}?`} confirm="Start now" onConfirm={start} onClose={onClose}>
      <p>The time begins now and cannot be stopped. You can do this interview only once.</p>
    </Ask>
  );
}

function Card({ card: c, blocked, onStart }: { card: InterviewCard; blocked: boolean; onStart: () => void }) {
  return (
    <section aria-label={`Interview ${c.number}`} className={`interview-card ${c.state}`}>
      <h2>Interview {c.number}</h2>
      <p className="muted">{LANGUAGE_NAMES[c.language]}, {count(c.minutes, 'minute')}, {count(c.stages, 'stage')}</p>
      <div className="interview-card-end">
        {c.state === 'new' && <><span className="muted">Not done yet</span><button type="button" className="button" disabled={blocked} onClick={onStart}>Start</button></>}
        {c.state === 'running' && <><span className="accent">Running</span><Link className="button primary" href={`/interview/${c.number}`}>Continue</Link></>}
        {c.done && (
          <>
            <span className={`status ${c.done.stagesPassed === c.stages ? 'ok' : ''}`}>
              {c.done.stagesPassed === c.stages && <Icon name="check" size={14} />}{c.done.stagesPassed} of {c.stages} passed, {shortDate(c.done.date)}
            </span>
            <Link className="button" href={`/interview/${c.number}`}>Result</Link>
          </>
        )}
      </div>
    </section>
  );
}

export function InterviewsPage() {
  const { data, error } = useApi<InterviewList>('/interviews');
  const language = useLanguage();
  const running = useRunning();
  const [, navigate] = useLocation();
  const [asked, setAsked] = useState<{ number: number; surprise: boolean } | null>(null);
  const [failed, setFailed] = useState('');
  const cards = (data?.interviews ?? []).filter((c) => c.language === language);
  const open = cards.filter((c) => c.state === 'new');
  return (
    <Page
      section="interview" title="Interview" note={<LanguageSwitch />}
      actions={<button type="button" className="button primary" disabled={open.length === 0 || running !== null}
        onClick={() => setAsked({ number: open[Math.floor(Math.random() * open.length)]!.number, surprise: true })}>Surprise me</button>}
    >
      <div className="scroll">
        {language === 'python' && <PythonNotice />}
        {data?.errors.map((text) => <p key={text} className="notice error"><Icon name="warn" tone="error" />{text}</p>)}
        {failed && <p role="alert" className="notice error"><Icon name="warn" tone="error" />{failed}</p>}
        {error && <Message title="The interviews could not be loaded"><p className="muted">{error}</p></Message>}
        {data && (
          <div className="groups interviews">
            <p className="intro">You see the problem only after the start, and then the time runs. There are no hints. Afterwards, it is a normal problem with hints and a solution.</p>
            {cards.length === 0 ? <Message title={`No ${LANGUAGE_NAMES[language]} interviews`} /> : (
              <div className="interview-cards">
                {cards.map((c) => <Card key={c.number} card={c} blocked={running !== null} onStart={() => setAsked({ number: c.number, surprise: false })} />)}
              </div>
            )}
          </div>
        )}
      </div>
      {asked && (
        <AskStart {...asked} onClose={() => setAsked(null)} onStarted={(message) => (message ? setFailed(message) : navigate(`/interview/${asked.number}`))} />
      )}
    </Page>
  );
}
