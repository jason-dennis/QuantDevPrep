import { beforeAll, describe, expect, test } from 'vitest';
import type { SetName } from '../../server/challenges/format.ts';
import type { Tools } from '../../server/challenges/project.ts';
import { runChallenge, type ChallengeResult } from '../../server/challenges/run.ts';
import { detectToolchain } from '../../server/runner/toolchain.ts';
import type { ProgressEvent } from '../../server/runner/types.ts';
import { cppStrategy, dummyChallenge, pythonStrategy } from '../dummy/challenge.ts';
import { python } from '../python.ts';

let cpp: Tools;
beforeAll(async () => {
  const found = await detectToolchain();
  if (!found.ok) throw new Error(found.message);
  cpp = { language: 'cpp', version: '', toolchain: found.toolchain };
});

const LANGUAGES = [
  {
    language: 'cpp' as const, file: 'strategy.h', skip: false, strategy: cppStrategy, broken: cppStrategy('return x;'), at: { line: 8, column: 16 }, tools: () => cpp,
    // What the strategy does from day 2 on
    nan: 'return day == 2 ? 0.0 / 0.0 : 20;', wrong: 'return day == 2 ? 5000 : 20;', crash: 'if (day == 2) __builtin_trap(); return 20;',
    endless: 'for (volatile int i = 0; day == 2; i = i + 1) {} return 20;', leaves: 'if (day == 2) std::exit(0); return 20;',
    prints: 'std::puts("hello"); return 25;', include: '#include <cstdio>\n#include <cstdlib>\n',
    values: { nan: 'is not a finite number', wrong: 'On day 2 of 4: play: the value is too large' },
  },
  {
    language: 'python' as const, file: 'strategy.py', skip: !python, strategy: pythonStrategy, broken: pythonStrategy('return = 1'), at: { line: 3, column: 16 },
    tools: (): Tools => ({ language: 'python', version: '', python: python! }),
    nan: 'return float("nan") if day == 2 else 20', wrong: 'return 5000 if day == 2 else 20', crash: 'import os; day == 2 and os.abort(); return 20',
    endless: '\n        while day == 2: pass\n        return 20', leaves: 'import os; day == 2 and os._exit(0); return 20',
    prints: 'print("hello"); return 25', include: '',
    values: { nan: 'is not a finite number', wrong: 'On day 2 of 4: ValueError: play: the value is too large' },
  },
];

for (const l of LANGUAGES) {
  describe.skipIf(l.skip).concurrent(l.language, () => {
    const code = (body: string): string => l.include + l.strategy(body);
    const run = (text: string, kind: SetName = 'score', settings = {}, report?: (e: ProgressEvent) => void): Promise<ChallengeResult> =>
      runChallenge(dummyChallenge(l.language, settings), text, kind, l.tools(), report);
    /** A run without points. */
    const failure = async (body: string, settings = {}): Promise<ChallengeResult['days']> => {
      const { compile, points, days } = await run(code(body), 'score', settings);
      expect(compile.diagnostics.filter((d) => d.kind === 'error')).toEqual([]);
      expect([points, days!.average]).toEqual([null, null]);
      expect(days!.error).not.toMatch(/77000/);
      return days;
    };

    test('a good strategy gets points and all details', async () => {
      const steps: string[] = [];
      const { compile, days, points, sanitizers } = await run(code(l.prints), 'practice', {}, (e) => { if (e.state !== 'active') steps.push(`${e.step} ${e.state}`); });
      expect(compile).toMatchObject({ ok: true, diagnostics: [] });
      expect(days).toMatchObject({ total: 3, average: 25, error: '', output: 'hello\nhello\nhello' });
      expect(points).toBe(150);
      expect(days!.days[1]).toMatchObject({ result: 25, details: [['Value', 25], ['Secret detail', 3]], chart: [0, 25, -5] });
      expect(days!.ms).toBeGreaterThan(0);
      if (l.language === 'cpp') expect(sanitizers).toMatchObject({ asan: { status: 'clean' }, ubsan: { status: 'clean' } });
      else expect(sanitizers).toBeUndefined();
      expect(steps).toEqual(['compile done', 'tests done', ...(l.language === 'cpp' ? ['asan_ubsan done'] : [])]);
    });

    test('points begin at 0', async () => {
      expect(await run(l.strategy('return -500;'))).toMatchObject({ points: 0, days: { average: -500 } });
    });

    test('a build error has a position in the strategy', async () => {
      const { compile, days, points } = await run(l.broken, 'practice');
      expect({ ok: compile.ok, days, points }).toEqual({ ok: false, days: null, points: null });
      expect(compile.diagnostics[0]).toMatchObject({ kind: 'error', file: l.file, line: l.at.line });
      expect(JSON.stringify(compile)).not.toContain('quantdevprep-job');
    });

    test('a wrong value, and a result that is not a number', async () => {
      expect((await failure(l.wrong))!.error).toBe(l.values.wrong);
      expect((await failure(l.nan))!).toMatchObject({ error: `The result of day 2 of 4 ${l.values.nan}` });
    });

    test('a crash, and a program that ends too early', async () => {
      const crash = await failure(l.crash);
      expect(crash!.error).toMatch(/^Crashed with SIG\w+ \(.+\), on day 2 of 4$/);
      expect(crash!.days).toHaveLength(1);
      expect((await failure(l.leaves))!.error).toBe('The program ended early with code 0, on day 2 of 4');
    });

    test('an endless loop is stopped', async () => {
      expect((await failure(l.endless, { timeLimitSeconds: 1 }))!.error).toBe('Stopped after 1 s, on day 2 of 4');
    });
  });
}

describe.concurrent('C++ only', () => {
  const practice = (text: string, settings = {}): Promise<ChallengeResult> => runChallenge(dummyChallenge('cpp', settings), text, 'practice', cpp);

  test('warnings are shown', async () => {
    const { compile, points } = await practice(cppStrategy('int unused = 1; return 20;'));
    expect(compile).toMatchObject({ ok: true, command: expect.stringContaining('-std=c++20 -O2 -Wall -Wextra'), diagnostics: [{ kind: 'warning', file: 'strategy.h', line: 8 }] });
    expect(points).toBe(100);
  });

  test('ASan and UBSan look at the first day', async () => {
    const { sanitizers, points } = await practice(`#include <climits>\n#include <vector>\n${cppStrategy('volatile int n = INT_MAX; n = n + day; std::vector<int> v(3); volatile std::size_t i = 3; volatile int x = v.data()[i]; (void)x; return 20;')}`);
    // The first finding of ASan stops the program, but the points come from the normal one.
    expect(points).toBe(100);
    expect(sanitizers!.ubsan).toMatchObject({ status: 'errors', reports: [{ title: expect.stringContaining('signed integer overflow'), file: 'strategy.h', line: 10, tests: ['day 1'] }] });
    expect(sanitizers!.asan).toMatchObject({ status: 'errors', reports: [{ title: 'heap-buffer-overflow', file: 'strategy.h', line: 10 }] });
  });

  test('the sanitizers have 3 times the time', async () => {
    const start = performance.now();
    const { days, sanitizers } = await practice(cppStrategy('for (volatile int i = 0; ; i = i + 1) {}'), { timeLimitSeconds: 0.5 });
    expect(days!.error).toBe('Stopped after 0.5 s, on day 1 of 3');
    expect(sanitizers!.asan).toMatchObject({ status: 'incomplete', message: 'Stopped after 1.5 s' });
    expect(performance.now() - start).toBeGreaterThan(2000);
  });

  test('without sanitizers, practice still works', async () => {
    if (cpp.language !== 'cpp') throw new Error();
    const toolchain = { ...cpp.toolchain, sanitizers: { asan: false, ubsan: false, tsan: false } };
    const { points, sanitizers } = await runChallenge(dummyChallenge(), cppStrategy('return 15;'), 'practice', { ...cpp, toolchain });
    expect([points, sanitizers!.asan.status, sanitizers!.ubsan.status]).toEqual([50, 'unavailable', 'unavailable']);
  });
});
