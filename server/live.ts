/** A state that the browser can follow while it changes. */
export class Live<State> {
  private listeners = new Set<(state: State) => void>();

  constructor(public state: State) {}

  subscribe(listener: (state: State) => void): () => void {
    this.listeners.add(listener);
    return () => this.listeners.delete(listener);
  }

  set(state: State): void {
    this.state = state;
    for (const listener of this.listeners) listener(state);
  }
}
