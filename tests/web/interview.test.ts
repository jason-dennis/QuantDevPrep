import { beforeEach, expect, test } from 'vitest';
import { dummyInterviews, SECRETS } from '../dummy/interviews.ts';
import { describePages, open, page, received, see, server } from './browser.ts';

const loaded = dummyInterviews(30);
const { problem } = loaded.interviews[0]!;
const button = (name: string | RegExp) => page.getByRole('button', { name, exact: true });
const MOD = process.platform === 'darwin' ? 'Meta' : 'Control';
const submit = () => page.getByRole('button', { name: /^Submit Ctrl/ });
/** Added to the real time. */
let ahead = 0;
beforeEach(() => { ahead = 0; });

describePages('interview', () => {
  test('from the card to the result and the problem list', async () => {
    await open('/interview');
    await see('30 minutes, 2 stages');
    expect(await page.locator('.interview-card').count()).toBe(1);
    await open('/problems');
    await see('No C++ problems yet');
    await open('/interview');
    await button('Surprise me').click();
    await see('The time begins now and cannot be stopped. You can do this interview only once.');
    await button('Cancel').click();
    for (const text of SECRETS) expect(received).not.toContain(text);
    await button('Start').click();
    await button('Start now').click();

    // The workspace has a clock, but no hints and no solution.
    await see('// TODO');
    expect(new URL(page.url()).pathname).toBe('/interview/1');
    expect(await page.getByRole('timer').textContent()).toMatch(/^(30:00|29:\d\d)$/);
    expect(await page.locator('.panel-tabs button').allTextContents()).toEqual(['Description', 'Notes']);
    expect(await page.locator('.running-bar').count()).toBe(0);

    // Other pages show the time, but not the title.
    await page.getByRole('link', { name: 'Dashboard' }).click();
    await see('Interview 1 is running.');
    expect(await page.locator('main').innerText()).not.toContain('Secret Sum');
    await page.getByRole('link', { name: 'Go back to it' }).click();
    await see('// TODO');

    await page.locator('.file-tree button', { hasText: 'add.cpp' }).click();
    await page.locator('.monaco-editor .view-lines').click();
    await page.keyboard.press(`${MOD}+A`);
    await page.keyboard.insertText(problem.stages[0]!.solution['src/add.cpp']!);
    await submit().click();
    await see('Stage 1 passed');

    // The last 5 minutes have another colour, and then the page changes by itself.
    ahead = 26 * 60_000;
    await page.reload();
    await page.locator('.clock.late').waitFor();
    const { running } = await (await fetch(`http://localhost:${server.port}/api/interviews/running`)).json() as { running: { remainingMs: number } };
    ahead += running.remainingMs - 5000;
    await page.reload();
    await page.getByRole('timer').getByText('0:02').waitFor();
    await see('The time was over');
    await see('Secret Sum is now a normal problem');
    expect(await page.locator('.score-points').innerText()).toMatch(/1 of 2/);
    expect(await page.locator('.interview-stages tbody tr').allInnerTexts()).toEqual([expect.stringMatching(/Add two numbers\s+Passed[\s\S]*1$/), expect.stringMatching(/Add a list of numbers\s+Not passed[\s\S]*0$/)]);
    await page.getByRole('textbox').fill('Read the statement first.');
    await page.waitForResponse((r) => r.url().endsWith('/reflection') && r.ok());
    await page.reload();
    await expect.poll(() => page.getByRole('textbox').inputValue()).toBe('Read the statement first.');

    await page.getByRole('link', { name: 'Dashboard' }).click();
    await see('1 of 2 stages passed');
    await page.getByRole('link', { name: 'Problems' }).first().click();
    await see('Upsolve');
    await see('0 of 1 solved');
    await page.getByRole('link', { name: 'Secret Sum' }).click();
    await button('Solution').click();
    await see('Show solution');
  });

  test('giving up ends it after a question', async () => {
    await open('/interview/1');
    await button('Start').click();
    await button('Start now').click();
    await button('Give up').click();
    await see('Give up this interview?');
    await page.locator('dialog .primary').click();
    await see('You gave up');
    await page.getByRole('link', { name: 'All interviews' }).click();
    await see('0 of 2 passed');
    expect(await button('Surprise me').isDisabled()).toBe(true);
  });
}, undefined, { interviews: loaded, clock: () => Date.now() + ahead });
