import { expect, test } from 'vitest';
import type { QuizList } from '../../server/api-types.ts';
import { dummyDrills } from '../dummy/drills.ts';
import { solveMaths } from '../dummy/solve-maths.ts';
import { describePages, expectOneRefusal, open, page, received, see, server } from './browser.ts';

const button = (name: string | RegExp) => page.getByRole('button', { name, exact: true });
const next = () => page.keyboard.press('Enter');
/** Added to the real time. */
let ahead = 0;

describePages('drills', () => {
  test('a quiz session with the keyboard only, from the dashboard to the summary', async () => {
    await open('/dashboard');
    await see('No quiz question is due');
    await see('4 new questions left');
    await page.getByRole('link', { name: 'Drills' }).click();
    await see('All sections together');
    expect(await page.locator('.language-switch').count()).toBe(0);
    await page.getByRole('link', { name: 'Start Dummy Section' }).click();

    // A wrong option: the right one is marked.
    await see('Which one is a fruit?');
    expect(received).not.toContain('It grows on a tree.');
    const options = await page.locator('.options button span').allTextContents();
    await page.keyboard.press(String(options.indexOf('Stone') + 1));
    await see('It grows on a tree.');
    expect(await page.locator('.options .right-one').innerText()).toContain('Apple');
    expect(await page.locator('.options .wrong-option').innerText()).toContain('Stone');
    await next();

    await see('Question 2 of 5');
    expectOneRefusal();
    await page.keyboard.type('a quarter');
    await next();
    await see('This is not a number.');
    await page.getByLabel('Your answer').fill('25');
    await next();
    await see('A quarter of 100.');
    await next();
    await see('What does this print?');
    await page.keyboard.type('[1,2]');
    await next();
    await see('A list.');
    await next();

    await see('Why test?');
    await page.keyboard.type('To find bugs');
    await page.keyboard.press('Control+Enter');
    await see('Which of these did you have?');
    await page.keyboard.press('1');
    await page.keyboard.press('2');
    expect(await page.locator('.points .on').count()).toBe(2);
    await next();
    await see('It saves time.');
    await next();

    // The wrong one comes again, and is in the summary.
    await see('once more');
    await page.keyboard.press(String((await page.locator('.options button span').allTextContents()).indexOf('Apple') + 1));
    await page.locator('.feedback.right').waitFor();
    await next();
    await see('1 question to learn');
    expect(await page.locator('.score-points').innerText()).toMatch(/3 of 4/);
    const { all } = await (await fetch(`http://localhost:${server.port}/api/drills/quiz`)).json() as QuizList;
    expect(all).toEqual({ total: 4, due: 1, new: 0, known: 0 });
    await page.getByRole('link', { name: 'Dashboard' }).click();
    await see('1 quiz question due');
  });

  test('a probability problem with a wrong answer, the hint and the right answer', async () => {
    await open('/drills/probability');
    await page.getByRole('link', { name: 'Three Coins' }).click();
    await see('What is the chance of exactly one head?');
    await page.keyboard.type('1/2');
    await next();
    await see('1/2 is not right. Try again.');
    expect(received).not.toMatch(/secret/);
    await button('Hint').click();
    await see('Count the secret cases.');
    await page.getByLabel('Your result').fill('37,5%');
    await next();
    await see('There are 8 secret cases.');
    await page.getByRole('link', { name: 'All problems' }).click();
    await see('Solved with the hint');
    await see('1 of 1 solved');

    // Only one problem is new now, and its topic is hidden.
    await page.getByRole('link', { name: 'Mixed' }).click();
    await see('What is the largest number?');
    expect(await page.locator('main').innerText()).not.toContain('Other Topic');
    await button('Show the answer').click();
    await see('It has secret sides.');
    await see('Other Topic');
    await next();
    await see('No new problems');
  });

  test('a data structure scenario with its change, and a second try', async () => {
    await open('/drills/structures');
    await page.getByRole('link', { name: 'Dummy Phone Book' }).click();
    await see('Find: 10 per second');
    expect(await page.getByRole('timer').textContent()).toMatch(/^(5:00|4:5\d)$/);
    await page.getByLabel('Your answer').fill('A map');
    await button(/^Compare/).click();
    await see('A secret trap.');
    expect(received).not.toContain('secret change');
    await page.getByLabel('Secret point one').check();
    await button('Continue').click();
    await see('Now a secret change comes.');
    await page.reload(); // nothing is lost
    await see('Now a secret change comes.');
    await page.getByLabel('Your answer').fill('A tree');
    await button(/^Compare/).click();
    await page.getByLabel('Late point one').check();
    await page.getByLabel('Late point two').check();
    await button('Continue').click();
    await see('Try it again');
    expect(await page.locator('.score-points').innerText()).toMatch(/3 of 5/);
    await button('Try it again').click();
    await see('1 earlier answer');
    expect(await page.locator('main').innerText()).not.toContain('A map');
    await page.locator('.stage-head').click();
    await see('A map');
    await page.getByRole('link', { name: 'Back to Choose the structure' }).click();
    await see('3 of 5 points');
  });

  test('mental maths keeps the focus and ends by itself', async () => {
    ahead = 0;
    await open('/drills/maths');
    await see('No complete run with level 1 and 2 minutes yet.');
    await button('Start').click();
    const question = page.locator('.maths-question');
    for (let i = 0; i < 3; i++) {
      await see(`Question ${i + 1}`);
      await page.keyboard.type(i === 1 ? '99999' : solveMaths(await question.innerText()));
      if (i === 0) await page.locator('.maths').click(); // the field keeps the focus
      await next();
    }
    await see('Question 4');
    await next();
    await see('Question 5');
    // The server is at the end, so the next answer does not count.
    ahead = 2 * 60_000;
    await page.keyboard.type('1');
    await next();
    await see('Skipped');
    expect(await page.locator('.maths-result').innerText()).toMatch(/1\s+point\s+Right\s+2\s+Wrong\s+1\s+Skipped\s+1\s+Per question\s+30\.0 s/);
    expect(await page.locator('.mistakes tbody tr').innerText()).toContain('99999');
    await see('Points of your last runs, level 1, 2 minutes');
  });
}, undefined, { drills: dummyDrills(), clock: () => Date.now() + ahead });
