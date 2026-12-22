import { spawn } from 'node:child_process';

export interface ProcessOptions {
  cwd: string;
  timeoutMs: number;
  outputBytes: number;
  env?: Record<string, string>;
}

export interface ProcessResult {
  code: number | null;
  signal: NodeJS.Signals | null;
  timedOut: boolean;
  /** Set when the program could not be started at all. */
  startError: string;
  stdout: string;
  stderr: string;
  /** The program wrote more to stderr than was kept. */
  stderrCut: boolean;
  ms: number;
}

const running = new Set<number>();

function killGroup(pid: number): void {
  try {
    process.kill(-pid, 'SIGKILL');
  } catch {
    // The whole group has already ended.
  }
}

/** Child groups are detached, so they would outlive this process otherwise. */
export function killAllProcesses(): void {
  for (const pid of running) killGroup(pid);
}
process.on('exit', killAllProcesses);

/** Only what compilers and tests need, so tested code sees no secrets. */
function baseEnvironment(): Record<string, string> {
  const env: Record<string, string> = { LC_ALL: 'C' };
  for (const key of ['PATH', 'HOME', 'TMPDIR', 'DEVELOPER_DIR', 'SDKROOT']) {
    const value = process.env[key];
    if (value) env[key] = value;
  }
  return env;
}

/** Keeps the first `limit` bytes and discards the rest. */
class Capture {
  private chunks: Buffer[] = [];
  private size = 0;
  cut = false;
  constructor(private limit: number) {}

  add(chunk: Buffer): void {
    const room = this.limit - this.size;
    if (chunk.length > room) this.cut = true;
    if (room <= 0) return;
    const part = chunk.subarray(0, room);
    this.chunks.push(part);
    this.size += part.length;
  }

  text(): string {
    return Buffer.concat(this.chunks).toString('utf8') + (this.cut ? '\n[output cut]' : '');
  }
}

/** Runs a program in its own process group and never rejects. */
export function runProcess(
  command: string, args: string[], options: ProcessOptions,
): Promise<ProcessResult> {
  return new Promise((resolve) => {
    const start = performance.now();
    const stdout = new Capture(options.outputBytes);
    const stderr = new Capture(options.outputBytes);
    let timedOut = false;
    let startError = '';

    const child = spawn(command, args, {
      cwd: options.cwd,
      env: { ...baseEnvironment(), ...options.env },
      stdio: ['ignore', 'pipe', 'pipe'],
      detached: true,
    });
    const pid = child.pid;
    if (pid !== undefined) running.add(pid);

    const timer = setTimeout(() => {
      timedOut = true;
      if (pid !== undefined) killGroup(pid);
    }, options.timeoutMs);

    child.stdout.on('data', (chunk: Buffer) => stdout.add(chunk));
    child.stderr.on('data', (chunk: Buffer) => stderr.add(chunk));
    child.on('error', (error) => { startError = error.message; });
    // Anything the program left running must go too. It may also hold the
    // output pipes open, which would delay "close".
    child.on('exit', () => {
      clearTimeout(timer);
      if (pid !== undefined) killGroup(pid);
    });
    child.on('close', (code, signal) => {
      clearTimeout(timer);
      if (pid !== undefined) running.delete(pid);
      resolve({
        code, signal, timedOut, startError,
        stdout: stdout.text(), stderr: stderr.text(), stderrCut: stderr.cut,
        ms: performance.now() - start,
      });
    });
  });
}
