import { useCallback, useEffect, useState } from 'react';

/** Calls the API. Errors carry the message of the server. */
export async function api<T>(path: string, options: RequestInit & { json?: unknown } = {}): Promise<T> {
  const { json, ...init } = options;
  if (json !== undefined) {
    init.body = JSON.stringify(json);
    init.headers = { 'Content-Type': 'application/json' };
  }
  let response: Response;
  try {
    response = await fetch(`/api${path}`, init);
  } catch {
    throw new Error('QuantDevPrep is not answering. Is it still running in the terminal?');
  }
  const body = await response.json().catch(() => null) as (T & { message?: string }) | null;
  if (!response.ok || body === null) throw new Error(body?.message ?? `The request failed (${response.status}).`);
  return body;
}

export interface Loaded<T> {
  data: T | null;
  error: string;
  reload: () => void;
}

export function useApi<T>(path: string): Loaded<T> {
  const [state, setState] = useState<{ data: T | null; error: string }>({ data: null, error: '' });
  const [round, setRound] = useState(0);
  useEffect(() => {
    let current = true;
    api<T>(path).then(
      (data) => { if (current) setState({ data, error: '' }); },
      (error: Error) => { if (current) setState({ data: null, error: error.message }); },
    );
    return () => { current = false; };
  }, [path, round]);
  return { ...state, reload: useCallback(() => setRound((n) => n + 1), []) };
}

export function useTitle(title: string): void {
  useEffect(() => { document.title = `${title} - QuantDevPrep`; }, [title]);
}
