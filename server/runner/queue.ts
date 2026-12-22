/** Runs jobs one at a time, in the order they were added. */
export class JobQueue {
  private last: Promise<unknown> = Promise.resolve();
  private count = 0;

  /** Jobs waiting or running. */
  get size(): number {
    return this.count;
  }

  add<T>(job: () => Promise<T>): Promise<T> {
    this.count++;
    const result = this.last.then(job).finally(() => { this.count--; });
    this.last = result.catch(() => undefined);
    return result;
  }
}
