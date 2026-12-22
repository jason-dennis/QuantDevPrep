import { useSyncExternalStore } from 'react';

export type Theme = 'dark' | 'light';

const listeners = new Set<() => void>();
const root = document.documentElement;

/** theme.js has already set it from the saved choice. */
export const getTheme = (): Theme => (root.dataset.theme === 'light' ? 'light' : 'dark');

export function onThemeChange(listener: () => void): () => void {
  listeners.add(listener);
  return () => { listeners.delete(listener); };
}

function show(theme: Theme): void {
  root.dataset.theme = theme;
  for (const listener of listeners) listener();
}

export function setTheme(theme: Theme): void {
  // Without storage, the choice lasts until the page is reloaded.
  try { localStorage.setItem('theme', theme); } catch { /* nothing to do */ }
  show(theme);
}

// Other open tabs follow.
window.addEventListener('storage', (e) => { if (e.key === 'theme') show(e.newValue === 'light' ? 'light' : 'dark'); });

export const useTheme = (): Theme => useSyncExternalStore(onThemeChange, getTheme);
