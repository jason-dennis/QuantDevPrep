import { execFileSync } from 'node:child_process';
import { mkdtempSync, readdirSync, realpathSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { afterAll, beforeAll, describe, expect, test } from 'vitest';
import { readFolder } from '../../server/runner/folder.ts';
import { runJob } from '../../server/runner/runner.ts';
import { detectToolchain, type Toolchain } from '../../server/runner/toolchain.ts';
import type { CppResult, JobKind, JobSpec, Limits, ProgressEvent } from '../../server/runner/types.ts';

// A folder of its own, to see that no job leaves anything behind.
process.env.TMPDIR = realpathSync(mkdtempSync(join(tmpdir(), 'quantdevprep-runner-')));

let toolchain: Toolchain;

beforeAll(async () => {
  const found = await detectToolchain();
  if (!found.ok) throw new Error(found.message);
  toolchain = found.toolchain;
  console.log(`Testing with ${JSON.stringify(toolchain)}`);
  // The sanitizers that must work in this environment, for example "asan,ubsan",
  // so that a broken probe cannot quietly turn these tests into "unavailable" checks.
  const expected = process.env.QDP_EXPECT_SANITIZERS?.split(',');
  if (expected) {
    const [asan, ubsan, tsan] = ['asan', 'ubsan', 'tsan'].map((name) => expected.includes(name));
    expect(toolchain).toMatchObject({ sanitizers: { asan, ubsan, tsan }, leaks: true });
  }
});

afterAll(() => rmSync(tmpdir(), { recursive: true, force: true }));

const folder = (name: string): Promise<JobSpec> =>
  readFolder(fileURLToPath(new URL(`../fixtures/runner/${name}`, import.meta.url)));

async function job(
  name: string, kind: JobKind = 'run', limits: Partial<Limits> = {}, report?: (e: ProgressEvent) => void,
): Promise<CppResult> {
  return runJob(await folder(name), kind, toolchain, report, limits);
}
const statuses = (r: CppResult) => Object.fromEntries(r.tests.map((t) => [t.name, t.status]));

describe.concurrent('runner', () => {
  test('passing: Run uses visible tests only', async () => {
    const r = await job('passing');
    expect(r.passed).toBe(true);
    expect(statuses(r)).toEqual({ adds_two_numbers: 'passed', adds_in_a_table: 'passed' });
    expect(r.sanitizers.ubsan.status).toMatch(/not_run|unavailable/);
    expect(r.bench.status).toBe('not_run');
  });

  test('passing: Submit runs everything in order', async () => {
    const events: ProgressEvent[] = [];
    const r = await job('passing', 'submit', {}, (e) => events.push(e));
    expect(r.passed).toBe(true);
    expect(r.compile.diagnostics).toEqual([]);
    expect(r.tests.map((t) => t.hidden)).toEqual([false, false, true]);
    for (const name of ['asan', 'ubsan', 'tsan'] as const)
      expect(r.sanitizers[name].status).toBe(toolchain.sanitizers[name] ? 'clean' : 'unavailable');
    expect(r.bench).toMatchObject({ status: 'ok', metrics: { description: '1,000,000 additions', operations: 1e6 } });
    const m = r.bench.metrics!;
    expect(m.p50Ns).toBeGreaterThan(0);
    expect(m.p99Ns).toBeGreaterThanOrEqual(m.p50Ns);
    expect([...new Set(events.map((e) => e.step))]).toEqual(['compile', 'tests', 'asan_ubsan', 'tsan', 'bench']);
  });

  test('disabled checks are not run and do not block', async () => {
    const spec = { ...await folder('passing'), checks: { asan: false, ubsan: false, tsan: false, benchmark: false } };
    const r = await runJob(spec, 'submit', toolchain);
    expect(r.passed).toBe(true);
    expect(Object.values(r.sanitizers).map((s) => s.status)).toEqual(['disabled', 'disabled', 'disabled']);
    expect(r.bench.status).toBe('disabled');
  });

  test('failing: reports expected and actual', async () => {
    const r = await job('failing');
    expect(r.passed).toBe(false);
    const by = Object.fromEntries(r.tests.map((t) => [t.name, t]));
    expect(by.zero!.status).toBe('passed');
    expect(by.signed_and_unsigned!.status).toBe('passed');
    expect(by.wrong_sum!.failures).toEqual([
      { file: 'tests/visible_tests.cpp', line: 11, expression: 'add(2, 3)', expected: '5', actual: '-1' },
    ]);
    expect(by.wrong_condition!.failures[0]).toMatchObject({ expression: '(add(1, 1) == 2)' });
    expect(by.wrong_optional!.failures[0]).toMatchObject({ expected: '10', actual: 'nullopt' });
    expect(by.wrong_text!.failures[0]).toMatchObject({ expected: '"ab"', actual: '"a\\"b\\n"' });
    expect(by.wrong_vector!.failures[0]).toMatchObject({ expected: '{2, 1}', actual: '{1, 2}' });
    expect(by.wrong_table!.failures[0]!.table).toEqual({
      columns: ['id', 'qty'], expected: [['1', '60'], ['2', '5']], actual: [['1', '50']],
    });
    expect(by.throws).toMatchObject({ status: 'failed', message: 'Uncaught exception: boom' });
    expect(by.fails_in_thread).toMatchObject({ status: 'failed', failures: [{ expected: '2', actual: '0' }] });
  });

  test('compile error: points at the line and runs nothing', async () => {
    const r = await job('compile-error', 'submit');
    expect(r.passed).toBe(false);
    expect(r.compile.ok).toBe(false);
    expect(r.tests).toEqual([]);
    expect(Object.values(r.sanitizers).map((s) => s.status)).not.toContain('clean');
    const errors = r.compile.diagnostics.filter((d) => d.kind === 'error');
    expect(errors).toHaveLength(1);
    expect(errors[0]).toMatchObject({ file: 'add.h', line: 3 });
    expect(errors[0]!.detail).toContain('return a + c;');
  });

  test('warnings are reported and do not block', async () => {
    const spec = await folder('passing');
    spec.files['src/add.cpp'] = '#include "add.h"\nint add(int a, int b) {\n    int unused;\n    return a + b;\n}\n';
    const r = await runJob(spec, 'run', toolchain);
    expect(r.passed).toBe(true);
    expect(r.compile.diagnostics).toMatchObject([{ kind: 'warning', file: 'src/add.cpp', line: 3 }]);
  });

  test('link error: names the missing function', async () => {
    const r = await job('link-error');
    expect(r.compile.ok).toBe(false);
    expect(r.compile.diagnostics.at(-1)!.message).toBe('Declared but not defined: add(int, int)');
  });

  test('crash: other tests still run', async () => {
    const r = await job('crash');
    expect(statuses(r)).toEqual({ before: 'passed', null_pointer_write: 'crashed', aborts: 'crashed', after: 'passed' });
    expect(r.tests[1]!.message).toMatch(/SIGSEGV|SIGBUS/);
    expect(r.tests[2]!.message).toContain('SIGABRT');
  });

  test('infinite loop: is stopped, and never counts as clean', async () => {
    const r = await job('infinite-loop', 'submit', { testMs: 1500 });
    expect(statuses(r)).toEqual({ before: 'passed', never_ends: 'timeout', after: 'passed' });
    expect(r.passed).toBe(false);
    for (const name of ['asan', 'ubsan', 'tsan'] as const)
      expect(r.sanitizers[name].status).toBe(toolchain.sanitizers[name] ? 'incomplete' : 'unavailable');
  });

  test('infinite loop: the total test time is limited', async () => {
    const r = await job('infinite-loop', 'run', { testMs: 1500, suiteMs: 1000 });
    expect(statuses(r)).toEqual({ before: 'passed', never_ends: 'timeout', after: 'not_run' });
    expect(r.passed).toBe(false);
  });

  test('memory error: ASan reports one bug once, with its position', async () => {
    const r = await job('memory-error', 'submit');
    if (!toolchain.sanitizers.asan) {
      expect(r.sanitizers.asan.status).toBe('unavailable');
      return;
    }
    expect(r.passed).toBe(false);
    expect(r.sanitizers.asan.status).toBe('errors');
    expect(r.sanitizers.asan.reports).toHaveLength(1);
    expect(r.sanitizers.asan.reports[0]).toMatchObject({
      title: 'heap-use-after-free', file: 'queue.h', line: 9, tests: ['pops', 'pops_again'],
    });
    expect(r.sanitizers.asan.reports[0]!.text).not.toContain(tmpdir());
    expect(r.sanitizers.ubsan.status).toBe('clean');
  });

  test('undefined behaviour: UBSan reports it', async () => {
    const r = await job('undefined-behaviour', 'submit');
    expect(r.sanitizers.ubsan.reports[0]).toMatchObject({ file: 'add.h', line: 3, tests: ['overflows'] });
    expect(r.sanitizers.ubsan.reports[0]!.title).toContain('signed integer overflow');
    expect(r.passed).toBe(false);
  });

  test('a flood on stderr cannot hide undefined behaviour', async () => {
    const spec = await folder('undefined-behaviour');
    spec.visibleTests = spec.visibleTests.replace('volatile int sum',
      'for (int i = 0; i < 200000; ++i) std::fputs("0123456789", stderr);\n    volatile int sum');
    const r = await runJob(spec, 'submit', toolchain);
    expect(['errors', 'incomplete']).toContain(r.sanitizers.ubsan.status);
    expect(r.passed).toBe(false);
  });

  test('data race: TSan reports it', async () => {
    const r = await job('data-race', 'submit');
    expect(statuses(r)).toEqual({ counts: 'passed' });
    if (!toolchain.sanitizers.tsan) {
      expect(r.sanitizers.tsan.status).toBe('unavailable');
      return;
    }
    expect(r.passed).toBe(false);
    expect(r.sanitizers.tsan.reports[0]).toMatchObject({ title: 'data race', file: 'counter.h', line: 5 });
  });

  test('early exits, floods, children and thread errors', async () => {
    const r = await job('stops');
    expect(statuses(r)).toEqual({
      exits_early: 'crashed', prints_results: 'crashed', prints_a_lot: 'passed', leaves_a_child: 'passed',
      overflows_stack: 'crashed', throws_in_thread: 'crashed', ends_normally: 'passed',
    });
    const flood = r.tests.find((t) => t.name === 'prints_a_lot')!;
    expect(flood.stdout.length).toBeLessThan(70_000);
    expect(flood.stdout).toContain('[output cut]');
  });

  test('a program that crashes before main stops every test', async () => {
    const spec = await folder('passing');
    spec.files['src/bad.cpp'] = '#include <cstdlib>\nstruct Bad { Bad() { std::abort(); } } bad;\n';
    const r = await runJob(spec, 'run', toolchain);
    expect(statuses(r)).toEqual({ adds_two_numbers: 'crashed', adds_in_a_table: 'crashed' });
  });

  test('compiling is limited too', async () => {
    const r = await job('passing', 'run', { compileMs: 30 });
    expect(r.compile).toMatchObject({ ok: false, timedOut: true });
  });

  test('unsafe paths are refused', async () => {
    const spec = await folder('passing');
    for (const path of ['../evil.h', '/tmp/evil.h', 'a/../../evil.h'])
      await expect(runJob({ ...spec, files: { [path]: '' } }, 'run', toolchain)).rejects.toThrow('Unsafe path');
  });
});

test('a missing compiler gives a clear message', async () => {
  const found = await detectToolchain('no-such-compiler');
  expect(found).toMatchObject({ ok: false, message: expect.stringContaining('no-such-compiler') });
});

test('a compiler that does not work is not reported as missing', async () => {
  expect(await detectToolchain('true')).toMatchObject({ ok: false, message: expect.stringContaining('was found, but it cannot build') });
});

test('nothing is left behind', () => {
  expect(readdirSync(tmpdir()).filter((n) => n.startsWith('quantdevprep-'))).toEqual([]);
  // Zombies are finished processes that only wait for the system to collect them.
  const processes = execFileSync('ps', ['-axo', 'stat=,command='], { encoding: 'utf8' }).split('\n');
  expect(processes.filter((p) => p.includes(join(tmpdir(), 'quantdevprep-job-')) && !p.startsWith('Z'))).toEqual([]);
});

test('a TSan that crashes when a thread waits still checks the other tests', async () => {
  const dir = mkdtempSync(join(tmpdir(), 'crashing-tsan-'));
  try {
    writeFileSync(join(dir, 'crash.h'), `#include <condition_variable>
#include <csignal>
#include <mutex>
#include <thread>
#include <unistd.h>
namespace std { struct crashing { template <class... A> void wait(A&&...) { ::kill(::getpid(), SIGILL); for (;;) ::pause(); } void notify_one() {} }; }
#define condition_variable crashing
`);
    // The real compiler, but waiting crashes in its TSan programs.
    writeFileSync(join(dir, 'c++'), `#!/bin/sh
case "$*" in *-fsanitize=thread*) set -- "$@" -include '${dir}/crash.h';; esac
exec ${toolchain.command} "$@"
`, { mode: 0o755 });
    const found = await detectToolchain(join(dir, 'c++'));
    if (!found.ok) throw new Error(found.message);
    expect(found.toolchain).toMatchObject({ sanitizers: toolchain.sanitizers, tsanCannotWait: toolchain.sanitizers.tsan });
    if (!toolchain.sanitizers.tsan) return;

    const waits = `#include <condition_variable>
#include <mutex>
#include <thread>
#include "test.h"
TEST(plain) { CHECK(true); }
TEST(waits) {
    std::mutex m;
    std::condition_variable changed;
    std::unique_lock lock(m);
    bool ready = false;
    std::thread other([&] { std::lock_guard guard(m); ready = true; changed.notify_one(); });
    while (!ready) changed.wait(lock);
    lock.unlock();
    other.join();
}
`;
    const race = 'TEST(races) {\n    int n = 0;\n    std::thread other([&] { for (int i = 0; i < 9999; ++i) ++n; });\n    for (int i = 0; i < 9999; ++i) ++n;\n    other.join();\n}\n';
    const submit = (visibleTests: string) => runJob(
      { language: 'cpp', files: {}, support: {}, visibleTests, checks: { asan: false, ubsan: false, tsan: true, benchmark: false } }, 'submit', found.toolchain);
    const partial = await submit(waits);
    expect(partial).toMatchObject({ passed: true, sanitizers: { tsan: { status: 'partial', message: expect.stringMatching(/could not check: waits$/), reports: [] } } });
    // A race in another test is still found, and still fails.
    const racing = await submit(waits + race);
    expect(racing).toMatchObject({ passed: false, sanitizers: { tsan: { status: 'errors', reports: [{ title: 'data race', tests: ['races'] }] } } });
    // The same crash without the known bug is not excused.
    const unknown = await runJob({ language: 'cpp', files: {}, support: {}, visibleTests: waits, checks: { asan: false, ubsan: false, tsan: true, benchmark: false } },
      'submit', { ...found.toolchain, tsanCannotWait: false });
    expect(unknown).toMatchObject({ passed: false, sanitizers: { tsan: { status: 'incomplete' } } });
  } finally {
    rmSync(dir, { recursive: true });
  }
});
