import { useEffect, useState } from 'react';

/** All saves run one after another, so an older version can never arrive last. */
let last: Promise<unknown> = Promise.resolve();
/** Settles once everything that was changed so far has been sent. */
export const allSaved = (): Promise<unknown> => last;

const DELAY = 600;
const RETRY = 3000;

export class Autosave<T extends object> {
  private pending: T | null = null;
  private timer: ReturnType<typeof setTimeout> | undefined;

  constructor(private send: (change: T, keepalive: boolean) => Promise<unknown>, private onError: (message: string) => void) {}

  /** Adds a change. Later changes replace the same fields of earlier ones. */
  change(change: T): void {
    this.pending = { ...this.pending, ...change };
    this.schedule(DELAY);
  }

  private schedule(delay: number): void {
    clearTimeout(this.timer);
    this.timer = setTimeout(() => void this.flush(), delay);
  }

  /** Takes what is not saved yet, for sending it with another request. */
  take(): T | null {
    const taken = this.pending;
    this.pending = null;
    clearTimeout(this.timer);
    return taken;
  }

  /** Puts back what could not be sent. Newer changes win. */
  giveBack(change: T | null): void {
    if (!change) return;
    this.pending = { ...change, ...this.pending };
    this.schedule(RETRY);
  }

  flush(leaving = false): Promise<unknown> {
    const change = this.take();
    if (!change) return last;
    const save = (): Promise<void> => this.send(change, leaving).then(
      () => this.onError(''),
      (error: Error) => {
        this.onError(error.message);
        this.giveBack(change);
      },
    );
    // A closing page has no time to wait for an earlier save.
    last = leaving ? save() : last.then(save);
    return last;
  }
}

/** An Autosave that also saves when the page is left. */
export function useAutosave<T extends object>(send: (change: T, keepalive: boolean) => Promise<unknown>): [Autosave<T>, string] {
  const [error, setError] = useState('');
  const [autosave] = useState(() => new Autosave<T>(send, setError));
  useEffect(() => {
    const leave = (): void => { void autosave.flush(true); };
    window.addEventListener('pagehide', leave);
    return () => {
      window.removeEventListener('pagehide', leave);
      void autosave.flush();
    };
  }, [autosave]);
  return [autosave, error];
}
