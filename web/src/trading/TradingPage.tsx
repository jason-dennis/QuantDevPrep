import { Link } from 'wouter';
import type { ChallengeList, ChallengeRow } from '../../../server/api-types.ts';
import { useApi } from '../api.ts';
import { count, points } from '../format.ts';
import { LANGUAGE_NAMES, LanguageSwitch, PythonNotice, useLanguage } from '../language.tsx';
import { Icon, Message, Page } from '../ui.tsx';

const DIFFICULTIES: ChallengeRow['difficulty'][] = ['Easy', 'Medium', 'Hard'];

export function TradingPage() {
  const { data, error } = useApi<ChallengeList>('/challenges');
  const language = useLanguage();
  const rows = (data?.challenges ?? []).filter((c) => c.language === language).sort((a, b) =>
    DIFFICULTIES.indexOf(a.difficulty) - DIFFICULTIES.indexOf(b.difficulty) || a.title.localeCompare(b.title, 'en'));
  return (
    <Page section="trading" title="Trading" note={<><LanguageSwitch />{data && <span className="label">{count(rows.length, 'challenge')}</span>}</>}>
      <div className="scroll">
        {language === 'python' && <PythonNotice />}
        {data?.errors.map((text) => <p key={text} className="notice error"><Icon name="warn" tone="error" />{text}</p>)}
        {error && <Message title="The challenges could not be loaded"><p className="muted">{error}</p></Message>}
        {data && (
          <div className="groups trading-list">
            <p className="simulated">All markets are simulated. A good score here does not mean that a strategy earns real money.</p>
            {rows.length === 0 ? <Message title={`No ${LANGUAGE_NAMES[language]} challenges`} /> : (
              <div className="group-card">
                <table className="problems challenges">
                  <colgroup><col /><col /><col /><col /></colgroup>
                  <thead>
                    <tr><th scope="col">Challenge</th><th scope="col">Difficulty</th><th scope="col" className="right">Best score</th><th scope="col" className="right">Final score</th></tr>
                  </thead>
                  <tbody>
                    {rows.map((c) => (
                      <tr key={c.id}>
                        <th scope="row" className="problem-title"><Link href={`/trading/${c.id}`}>{c.title}</Link><p>{c.summary}</p></th>
                        <td><span className={`difficulty ${c.difficulty.toLowerCase()}`}>{c.difficulty}</span></td>
                        <td className="right">{c.bestScore === null ? <span className="muted">Not scored yet</span> : <strong>{points(c.bestScore)}</strong>}</td>
                        <td className="right">{c.finalScore === null ? <span className="muted">–</span> : <strong>{points(c.finalScore)}</strong>}</td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            )}
          </div>
        )}
      </div>
    </Page>
  );
}
