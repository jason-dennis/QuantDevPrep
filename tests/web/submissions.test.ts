import { expect, test } from 'vitest';
import { addSubmission } from '../helpers.ts';
import { describePages, open, page, see, server } from './browser.ts';

const button = (name: string) => page.getByRole('button', { name, exact: true });
const lines = () => page.locator('.code-line').allInnerTexts().then((all) => all.map((t) => t.replace(/\s+/g, ' ').trim()));

describePages('submissions', () => {
  test('list, filter, code and diff', async () => {
    const { db } = server;
    const many = Array.from({ length: 20 }, (_, i) => `// ${i + 1}`);
    const missing = { status: 'unavailable' as const, message: '', reports: [] };
    addSubmission(db, { files: { 'src/add.cpp': 'int a = 1; // <b>&amp;\n', 'src/same.h': '//' } });
    addSubmission(db, { id: 'other', title: 'Other', sanitizers: { tsan: missing } });
    addSubmission(db, { files: { 'src/add.cpp': 'int a = 2; // <b>&amp;\n', 'src/same.h': '//', 'src/long.cpp': many.join('\n') } });
    addSubmission(db, {
      stage: 2, title: 'Dummy Add 2', passed: false, files: { 'src/add.cpp': 'int a = 2; // <b>&amp;\n', 'src/same.h': '//', 'src/long.cpp': many.with(10, 'new').join('\n') },
      tests: [{ name: 'slow_test', hidden: false, status: 'timeout', ms: 1, message: '', failures: [], source: '', output: '' }],
    });

    await open('/submissions');
    await see('4 submissions');
    // A sanitizer that did not run is never shown as clean.
    await see('TSan not available');
    expect(await page.locator('main select').locator('option').allTextContents()).toEqual(['All problems', 'Dummy Add 2', 'Other']);
    await page.locator('main select').selectOption('Dummy Add 2');
    await see('3 submissions');
    await page.getByRole('link', { name: 'Open submission 1' }).click();
    await page.getByRole('heading', { name: 'Submission #1' }).waitFor();
    await expect.poll(lines).toEqual(['1 int a = 1; // <b>&amp;']);
    await see('This stage has no benchmark.');

    // The first submission is compared with the next, all others with the one before.
    await button('Diff').click();
    await see('since #3');
    expect(await page.locator('.file-bar button').allTextContents()).toEqual(['src/add.cpp', 'src/long.cpp']);
    await expect.poll(lines).toEqual(['1 - int a = 2; // <b>&amp;', '1 + int a = 1; // <b>&amp;']);
    await button('src/long.cpp').click();
    await see('0 added, 20 removed since #3');

    await page.getByRole('link', { name: /#4, stage 2/ }).click();
    await see('1 added, 1 removed since #3');
    await see('6 unchanged lines');
    expect(await lines()).toHaveLength(12);
    await see('Stopped');
    await see('slow_test');
    await button('#1').click();
    await see('since #1');
    await page.getByRole('link', { name: /#3, stage 1/ }).click();
    await see('since #1');

    // The filter is still there.
    await page.getByRole('link', { name: 'All submissions' }).click();
    await see('3 submissions');
  });

  test('a partly checked sanitizer says so', async () => {
    addSubmission(server.db, { sanitizers: { tsan: { status: 'partial', message: 'It could not check: waits', reports: [] } } });
    await open('/submissions');
    await see('TSan partly checked');
    await page.getByRole('link', { name: 'Open submission 1' }).click();
    await see('No errors, but not every test could be checked');
  });

  test('one submission, equal code and unknown numbers', async () => {
    addSubmission(server.db);
    await open('/submissions/1');
    await button('Diff').click();
    await see('This is the only submission of this problem');
    addSubmission(server.db);
    await page.reload();
    await button('Diff').click();
    await see('The code is the same as in #2.');
    await open('/submissions/99');
    await see('This submission cannot be shown');
  });

  test('an empty history says what fills it', async () => {
    await open('/submissions');
    await see('No submissions yet');
  });
});
