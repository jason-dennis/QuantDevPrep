import { mkdtemp, readdir, readFile, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { runProcess, type ProcessResult } from './process.ts';
import { makeTempFolder, removeTempFolder } from './temp.ts';
import type { SanitizerName } from './types.ts';

export interface Toolchain {
  /** Command name, for example "clang++". */
  command: string;
  version: string;
  sanitizers: Record<SanitizerName, boolean>;
  /** ASan can also report leaks. Apple's ASan cannot. */
  leaks: boolean;
  /** Put in front of TSan programs, for example ["setarch", "-R"]. */
  tsanPrefix: string[];
  /** TSan programs crash with SIGILL as soon as a thread waits for a condition_variable. */
  tsanCannotWait: boolean;
}

export type ToolchainResult =
  | { ok: true; toolchain: Toolchain }
  | { ok: false; message: string };

export const SANITIZE_FLAGS = ['-g', '-O1', '-fno-omit-frame-pointer'];

export function sanitizerEnvironment(logPath: string, leaks: boolean): Record<string, string> {
  return {
    ASAN_OPTIONS: `log_path=${logPath}:abort_on_error=0:detect_leaks=${leaks ? 1 : 0}`,
    UBSAN_OPTIONS: `log_path=${logPath}:print_stacktrace=1:abort_on_error=0`,
    TSAN_OPTIONS: `log_path=${logPath}:abort_on_error=0:halt_on_error=0`,
  };
}

/** Reads every file the sanitizer runtime wrote for one process. */
export async function readSanitizerLogs(dir: string, prefix: string): Promise<string> {
  const names = (await readdir(dir)).filter((n) => n.startsWith(`${prefix}.`)).sort();
  const texts = await Promise.all(names.map((n) => readFile(join(dir, n), 'utf8')));
  return texts.join('\n').slice(0, 256 * 1024);
}

const PROBES = {
  works: '#include <concepts>\n#include <vector>\ntemplate <std::integral T> T f(T x) { return x; }\nint main() { std::vector<int> v{0}; return f(v[0]); }\n',
  asan: 'int main() { int* volatile p = new int[4]{}; delete[] p; volatile int x = p[1]; return x == 5; }\n',
  leaks: '#include <cstdlib>\nvoid* volatile p;\nint main() { p = std::malloc(77); p = nullptr; }\n',
  ubsan: 'int main() { volatile int x = 2147483647; volatile int y = x + 1; return y == 5; }\n',
  // A race, and then a thread that really waits. The TSan of g++ 16.2 crashes
  // there on Fedora 45 for ARM: its library makes a jump that the CPU forbids.
  tsan: `#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>
int x;
int main() {
    std::thread a([] { for (int i = 0; i < 9999; ++i) ++x; });
    for (int i = 0; i < 9999; ++i) ++x;
    a.join();
    std::mutex m;
    std::condition_variable changed;
    bool waiting = false, go = false;
    std::thread b([&] {
        std::unique_lock lock(m);
        waiting = true;
        while (!go) changed.wait(lock);
    });
    for (bool ready = false; !ready; std::this_thread::yield()) {
        std::lock_guard lock(m);
        ready = go = waiting;
    }
    changed.notify_one();
    b.join();
    std::puts("survived");
}
`,
};

/**
 * A sanitizer counts as available only if it really finds a planted bug.
 * Compiling proves little: with an old toolchain on a newer macOS, for
 * example, sanitizer programs build and then crash before main().
 * Returns the reason if the compiler itself does not work, or '' if there is none.
 */
async function probe(command: string, dir: string): Promise<Toolchain | string> {
  const run = (cmd: string, args: string[], env = {}): Promise<ProcessResult> =>
    runProcess(cmd, args, { cwd: dir, timeoutMs: 30_000, outputBytes: 64 * 1024, env });
  let output = '';
  const build = async (name: keyof typeof PROBES, flags: string[]): Promise<boolean> => {
    await writeFile(join(dir, `${name}.cpp`), PROBES[name]);
    const r = await run(command, ['-std=c++20', '-pthread', ...flags, `${name}.cpp`, '-o', name]);
    if (r.code !== 0) output = r.stderr;
    return r.code === 0;
  };
  const finds = async (
    name: keyof typeof PROBES, flag: string, expected: string, leaks = false,
  ): Promise<boolean> => {
    if (!await build(name, [...SANITIZE_FLAGS, `-fsanitize=${flag}`])) return false;
    await run(join(dir, name), [], sanitizerEnvironment(join(dir, `${name}-log`), leaks));
    return (await readSanitizerLogs(dir, `${name}-log`)).includes(expected);
  };
  /** Newer Linux kernels place memory where older TSan runtimes cannot work. */
  const findTsan = async (): Promise<Pick<Toolchain, 'tsanPrefix' | 'tsanCannotWait'> | null> => {
    if (!await build('tsan', [...SANITIZE_FLAGS, '-fsanitize=thread'])) return null;
    const program = join(dir, 'tsan');
    for (const prefix of process.platform === 'linux' ? [[], ['setarch', '-R']] : [[]]) {
      const log = `tsan-log${prefix.length}`;
      const [first, ...args] = [...prefix, program];
      const { stdout, signal } = await run(first!, args, sanitizerEnvironment(join(dir, log), false));
      if (!(await readSanitizerLogs(dir, log)).includes('data race')) continue;
      const survived = stdout.includes('survived');
      if (survived || signal === 'SIGILL') return { tsanPrefix: prefix, tsanCannotWait: !survived };
    }
    return null;
  };

  const version = await run(command, ['--version']);
  if (version.code !== 0) return '';
  if (!await build('works', [])) return /error: (.+)/.exec(output)?.[1] ?? 'the build failed';
  if ((await run(join(dir, 'works'), [])).code !== 0) return 'its programs do not start';

  const [asan, leaks, ubsan, tsan] = await Promise.all([
    finds('asan', 'address', 'heap-use-after-free'),
    finds('leaks', 'address', 'detected memory leaks', true),
    finds('ubsan', 'undefined', 'signed integer overflow'),
    findTsan(),
  ]);
  return {
    command,
    version: version.stdout.split('\n')[0]!.trim(),
    sanitizers: { asan, ubsan, tsan: tsan !== null },
    leaks: asan && leaks,
    tsanPrefix: tsan?.tsanPrefix ?? [],
    tsanCannotWait: tsan?.tsanCannotWait ?? false,
  };
}

const INSTALL = process.platform === 'darwin'
  ? 'Install the Command Line Tools with: xcode-select --install'
  : 'On Fedora, install one with: sudo dnf install clang compiler-rt';

/** Finds clang++ or g++, preferring the one with more working sanitizers. */
export async function detectToolchain(override = process.env.QDP_CXX): Promise<ToolchainResult> {
  const dir = makeTempFolder('probe');
  try {
    if (process.platform === 'darwin' && !override) {
      // Without the tools, /usr/bin/clang++ only opens an install dialog.
      const tools = await runProcess('xcode-select', ['-p'], { cwd: dir, timeoutMs: 10_000, outputBytes: 4096 });
      if (tools.code !== 0) return { ok: false, message: `No C++ compiler was found. ${INSTALL}` };
    }
    let best: Toolchain | null = null;
    let broken = '';
    const score = (t: Toolchain): number =>
      Object.values(t.sanitizers).filter(Boolean).length;
    for (const command of override ? [override] : ['clang++', 'g++']) {
      const sub = await mkdtemp(join(dir, 'cxx-'));
      const found = await probe(command, sub);
      if (typeof found === 'string') broken ||= found && `${command} was found, but it cannot build a small C++20 program: ${found}.`;
      else if (!best || score(found) > score(best)) best = found;
      if (best && score(best) === 3) break;
    }
    if (best) return { ok: true, toolchain: best };
    return {
      ok: false,
      message: override
        ? `QDP_CXX is set to "${override}", but it cannot build C++20 programs.${broken && ` ${broken}`}`
        : broken || `No C++ compiler that can build C++20 was found (tried clang++ and g++). ${INSTALL}`,
    };
  } finally {
    await removeTempFolder(dir);
  }
}
