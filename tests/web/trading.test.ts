import { expect, test } from 'vitest';
import type { ChallengeView } from '../../server/api-types.ts';
import { cppStrategy, dummyChallenge, pythonStrategy } from '../dummy/challenge.ts';
import { python } from '../python.ts';
import { describePages, open, page, received, see, server, withoutPython } from './browser.ts';

const button = (name: string | RegExp) => page.getByRole('button', { name, exact: true });
const MOD = process.platform === 'darwin' ? 'Meta' : 'Control';
const write = async (text: string) => {
  await page.locator('.monaco-editor .view-lines').click();
  await page.keyboard.press(`${MOD}+A`);
  await page.keyboard.insertText(text);
};
const saved = async () => (await (await fetch(`http://localhost:${server.port}/api/challenges/dummy-game`)).json() as ChallengeView).files[0]!.content;
const results = () => page.getByRole('region', { name: 'Results' });

const loaded = {
  challenges: new Map([dummyChallenge(), dummyChallenge('python')].map((c) => [c.id, c])),
  skipped: [{ folder: 'broken', issues: [{ path: 'challenge.json', message: 'This file is missing.' }] }],
};

describePages('trading', () => {
  test('from the list to a score and the final run', async () => {
    await open('/dashboard');
    await page.getByRole('link', { name: 'Trading' }).click();
    await see('All markets are simulated. A good score here does not mean that a strategy earns real money.');
    await see('The folder challenges/broken is not a valid challenge');
    await see('Not scored yet');
    expect(await page.locator('.problem-title a').allTextContents()).toEqual(['Dummy Game']);
    await page.getByRole('link', { name: 'Dummy Game' }).click();
    await see('Return a number from');
    await see('// TODO');

    // Practice: more than 100 points, every day, and the output
    const good = `#include <cstdio>\n${cppStrategy('std::puts("printed"); return 25 + day;')}`;
    await write(good);
    await page.keyboard.press('Control+Enter');
    await see('Average result');
    expect(await page.locator('.score-points strong').textContent()).toBe('170');
    expect(await results().innerText()).toMatch(/Time\s+\d+\.\d\d s of 3 s/);
    const bar = (await page.locator('.points-track').boundingBox())!;
    for (const inside of ['.points-fill', '.points-extra', '.points-labels span:last-child']) {
      const box = (await page.locator(inside).boundingBox())!;
      expect([box.x >= bar.x - 1, box.x + box.width <= bar.x + bar.width + 1]).toEqual([true, true]);
    }
    expect(await page.locator('.days thead th').allTextContents()).toEqual(['Day', 'Result', 'Value', 'Secret detail']);
    expect(await page.locator('.days tbody tr').nth(1).locator('td').allTextContents()).toEqual(['27', '27', '3.00']);
    await page.locator('.days tbody tr').nth(1).click();
    await page.getByRole('img', { name: 'Day 2. Smallest value -5, largest value 27.' }).waitFor();
    await button('Output').click();
    await see('printed');
    await button('Sanitizers').click();
    expect(await page.locator('.sanitizer-row').allInnerTexts()).toHaveLength(2);

    // Score: only the points. Clearly worse than practice, because these days have other results.
    await write(cppStrategy('static int calls = 0; ++calls; return calls > 3 ? -100 : 25;'));
    await page.keyboard.press('Control+Shift+Enter');
    await see('Your strategy may fit the practice days too closely.');
    expect(await page.locator('.new-best').count()).toBe(0);
    await write(good);
    await page.getByRole('button', { name: /^Score Ctrl/ }).click();
    await see('New best score');
    expect(await page.locator('.score-points strong').textContent()).toBe('175');
    await page.reload();
    await see('New best score');
    await see('Best score 175');
    expect(await page.locator('.days').count()).toBe(0);

    // Final: only after the question, and only once
    await button('Final').click();
    await see('You can do this only once for this challenge. These days show how good your strategy is on new data.');
    await button('Cancel').click();
    expect(await button('Final').isEnabled()).toBe(true);
    await button('Final').click();
    await button('Start final run').click();
    await see('Final 175');
    await page.reload();
    await see('Final 175');
    expect(await page.locator('.page-actions button').last().isDisabled()).toBe(true);
    await page.getByRole('button', { name: /^Practice Ctrl/ }).click();
    await page.locator('.days').waitFor();
    await button('Final 175').click();
    await see('You did the final run on');
    for (const secret of [/77000|88000/, /simple secret/, /reference secret/]) expect(received).not.toMatch(secret);

    await page.getByRole('link', { name: 'Trading' }).first().click();
    await see('Not a valid challenge'.toLowerCase());
    expect(await page.locator('.challenges tbody td').allTextContents()).toEqual(['Easy', '175', '175']);
    await page.getByRole('link', { name: 'Dashboard' }).click();
    await see('Best trading scores');
    expect(await page.locator('.best-scores tr').allInnerTexts()).toEqual([expect.stringMatching(/^Dummy Game\s+175$/)]);
    expect(await page.locator('.best-scores th').evaluate((th) => th.scrollWidth <= th.clientWidth)).toBe(true);
  });

  test('errors, history, reset, hints and the reference', async () => {
    await open('/trading/dummy-game');
    await see('// TODO');
    await button('History').click();
    await see('No score or final run yet.');
    await write(cppStrategy('return x;'));
    await page.getByRole('button', { name: /^Practice Ctrl/ }).click();
    await page.getByRole('button', { name: /^strategy\.h:\d+/ }).click();
    await page.locator('.error-number').waitFor({ state: 'attached' });
    await button('Results').click();
    await see('No points.');
    await write(cppStrategy('return 15;'));
    await page.getByRole('button', { name: /^Score Ctrl/ }).click();
    await see('New best score');
    // The editor indents typed text, so this is not exactly what was written above.
    const old = await saved();
    expect(old).toContain('return 15;');
    await write(cppStrategy('return day == 2 ? 5000 : 20;'));
    await page.getByRole('button', { name: /^Score Ctrl/ }).click();
    await see('On day 2 of 4: play: the value is too large.');

    await see('Points of your score runs');
    expect(await page.locator('.history-points').allTextContents()).toEqual(['No points', '50 points']);
    await page.locator('.stage-head').nth(1).click();
    await button('Use this code again').click();
    await see('It replaces your current code in the editor.');
    await button('Use this code').click();
    await expect.poll(saved).toBe(old);
    await button('Reset to starter').click();
    await button('Reset').click();
    await expect.poll(saved).toContain('TODO');
    await see('// TODO');

    await button('run_day.cpp').click();
    await see('Read-only');
    await button('Hints').click();
    await button('Show hint 1').click();
    await see('A larger number is better.');
    expect(received).not.toContain('Try 30.');
    await button('Show the reference strategy').click();
    await see('It is better to do it first');
    expect(received).not.toContain('the reference secret');
    await button('Show strategy').click();
    await see('the reference secret');
  });

  test.skipIf(!python)('Python has its own list and no sanitizers', async () => {
    await open('/trading');
    await see('Dummy Game');
    await button('Python').click();
    await expect.poll(() => page.locator('.problem-title a').allTextContents()).toEqual(['Python Dummy Game']);
    await page.getByRole('link', { name: 'Python Dummy Game' }).click();
    await see('# TODO');
    expect(await page.locator('.result-tabs button').allInnerTexts()).toEqual(['Results', 'Output', 'Syntax check']);
    await write(pythonStrategy('return 15'));
    await page.keyboard.press('Control+Enter');
    await see('Average result');
    expect(await page.locator('.score-points strong').textContent()).toBe('50');
  });

  test('without Python, only the Python side says what to do', async () => {
    withoutPython('Run "npm run setup-python" first');
    await open('/trading');
    await see('Dummy Game');
    expect(await page.getByText('setup-python').count()).toBe(0);
    await button('Python').click();
    await see('Run "npm run setup-python" first');
    await open('/trading/py-dummy-game');
    await see('Run "npm run setup-python" first');
  });
}, loaded);
