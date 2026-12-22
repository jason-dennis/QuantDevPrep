import { expect, test } from 'vitest';
import { linkDiagnostic, parseDiagnostics } from '../../server/runner/diagnostics.ts';
import { JobQueue } from '../../server/runner/queue.ts';
import { mergeReports, parseSanitizerLog } from '../../server/runner/sanitizers.ts';

test('GCC diagnostics', () => {
  const found = parseDiagnostics([
    'In file included from tests/visible_tests.cpp:1:',
    './include/a.h: In member function ‘void A::f()’:',
    "./include/a.h:23:21: error: assignment of read-only location ‘x’",
    '   23 |         x -= 1;',
    '      |         ~~^~~~',
    "./include/a.h:20:3: note: declared here",
  ].join('\n'));
  expect(found).toEqual([{
    kind: 'error', file: 'include/a.h', line: 23, column: 21, message: 'assignment of read-only location ‘x’',
    detail: '   23 |         x -= 1;\n      |         ~~^~~~\ninclude/a.h:20: note: declared here',
  }]);
});

test('linker messages from both platforms', () => {
  expect(linkDiagnostic("a.cpp:(.text+0x1): undefined reference to `add(int, int)'").message)
    .toBe('Declared but not defined: add(int, int)');
  expect(linkDiagnostic('Undefined symbols for architecture arm64:\n  "add(int, int)", referenced from:\n').message)
    .toBe('Declared but not defined: add(int, int)');
});

test('one log can hold several reports, and frames may show only a base name', () => {
  const log = [
    'src/a.cpp:4:5: runtime error: signed integer overflow',
    '=================================================================',
    '==12==ERROR: AddressSanitizer: attempting double-free on 0x1 in thread T0:',
    '    #0 0x1 in free+0x1 (lib:arm64+0x1)',
    '    #1 0x2 in A::f() a.cpp:28',
    '==12==ERROR: LeakSanitizer: detected memory leaks',
  ].join('\n');
  const reports = parseSanitizerLog(log, ['src/a.cpp'], 't1');
  expect(reports.map((r) => [r.sanitizer, r.title, r.file, r.line])).toEqual([
    ['ubsan', 'signed integer overflow', 'src/a.cpp', 4],
    ['asan', 'double-free', 'src/a.cpp', 28],
    ['asan', 'memory leak', '', 0],
  ]);
  expect(mergeReports([...reports, ...parseSanitizerLog(log, ['src/a.cpp'], 't2')])[1]!.tests).toEqual(['t1', 't2']);
});

test('the queue runs one job at a time and survives a failing job', async () => {
  const queue = new JobQueue();
  let active = 0;
  let most = 0;
  const work = (fail: boolean) => async () => {
    most = Math.max(most, ++active);
    await new Promise((r) => setTimeout(r, 5));
    active--;
    if (fail) throw new Error('failed');
    return 'ok';
  };
  const results = await Promise.allSettled([queue.add(work(false)), queue.add(work(true)), queue.add(work(false))]);
  expect(results.map((r) => r.status)).toEqual(['fulfilled', 'rejected', 'fulfilled']);
  expect(most).toBe(1);
  expect(queue.size).toBe(0);
});
