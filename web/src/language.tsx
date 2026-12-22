// C++ and Python problems are two separate lists. The choice is remembered, like the theme.
import { useSyncExternalStore } from 'react';
import type { Language, PythonStatus } from '../../server/api-types.ts';
import { useApi } from './api.ts';
import { Icon } from './ui.tsx';

export const LANGUAGE_NAMES: Record<Language, string> = { cpp: 'C++', python: 'Python' };
const LANGUAGES: Language[] = ['cpp', 'python'];

const listeners = new Set<() => void>();
let language: Language = 'cpp';
try { if (localStorage.getItem('language') === 'python') language = 'python'; } catch { /* the choice lasts until the page is reloaded */ }

export function setLanguage(next: Language): void {
  if (next === language) return;
  language = next;
  try { localStorage.setItem('language', next); } catch { /* see above */ }
  for (const listener of listeners) listener();
}

export const useLanguage = (): Language => useSyncExternalStore((listener) => {
  listeners.add(listener);
  return () => { listeners.delete(listener); };
}, () => language);

export function LanguageSwitch() {
  const current = useLanguage();
  return (
    <div role="group" aria-label="Language" className="language-switch">
      {LANGUAGES.map((l) => <button key={l} type="button" aria-pressed={l === current} onClick={() => setLanguage(l)}>{LANGUAGE_NAMES[l]}</button>)}
    </div>
  );
}

/** Says what to do if Python problems cannot run on this computer. */
export function PythonNotice() {
  const { data } = useApi<PythonStatus>('/python');
  if (data?.state !== 'missing') return null;
  return <p role="status" className="notice"><Icon name="warn" tone="accent" />{data.message}</p>;
}
