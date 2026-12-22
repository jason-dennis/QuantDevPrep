// Uses the built app in a real browser: npm test builds it first.
import { expect, test } from 'vitest';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { zipFiles } from '../dummy/zip-writer.ts';
import { describePages, open, page, see, server } from './browser.ts';

const zip = (edit: (f: Record<string, string>) => void = () => {}) => {
  const files = dummyFiles();
  edit(files);
  return { name: 'dummy.zip', mimeType: 'application/zip', buffer: zipFiles(files) };
};
const importZip = async (file: ReturnType<typeof zip>) => { await page.locator('input[type=file]').setInputFiles(file); };

describePages('pages', () => {
  test('import, reload, review and publish', async () => {
    await open('/');
    await see('You have not started a problem yet.');
    await see('of 0 problems solved');
    await page.getByRole('link', { name: 'Choose a problem' }).click();
    await see('No problems yet');
    await page.getByRole('main').getByRole('link', { name: 'Add problem' }).first().click();
    await see('Only import zips you trust.');
    await importZip(zip());
    await see('Verifying the solution of “Dummy Add”');
    await page.reload(); // the import goes on, and the page finds it again
    await see('is ready to publish');
    await page.getByRole('link', { name: 'Review and publish' }).click();

    await see('Build a tiny library that adds numbers.');
    expect(await page.locator('.review-side input, .review-main input, .review-main textarea').count()).toBe(0);
    await page.getByRole('button', { name: /adds_negative_numbers/ }).click();
    await see('CHECK_SUM(-2, -3, -5)');
    await page.getByRole('button', { name: /^2\. Add a list/ }).click();
    await page.getByRole('button', { name: 'Model solution' }).click();
    await page.getByRole('button', { name: 'src/add.cpp' }).click();
    await see('sum = add(sum, n)');
    await page.getByRole('button', { name: 'Benchmark' }).click();
    await see('100,000 lists of 100 numbers');
    await page.getByRole('button', { name: 'Publish to my list' }).click();
    await see('1 problem');
    await page.getByRole('link', { name: 'Dummy Add' }).waitFor();
  });

  test('no introduction leaves no empty space', async () => {
    const { description: _, ...rest } = dummyManifest();
    await server.addDraft({ ...rest, description: undefined });
    await open('/drafts/dummy-add');
    await see('Category');
    expect(await page.getByText('Introduction').count()).toBe(0);
  });

  test('invalid zips and failed verification cannot be published', async () => {
    await open('/add');
    await importZip(zip((f) => { delete f['stages/01/description.md']; f['stages/01/x'] = ''; }));
    await see('Invalid zip: 2 problems found');
    await see('stages/01/description.md');
    await importZip(zip((f) => { f['stages/01/solution/src/add.cpp'] = f['stages/01/solution/src/add.cpp']!.replace('a + b', 'a - b'); }));
    await see('Verification failed in stage 1: Add two numbers');
    await see(/expected 5/);
    expect(await page.getByRole('link', { name: 'Review and publish' }).count()).toBe(0);
    await importZip({ ...zip(), name: 'notes.txt' });
    await see('Choose one .zip file.');
  });

  test('an existing id asks first; drafts can be discarded', async () => {
    await server.addDraft({});
    await server.store.publish('dummy-add');
    await open('/add');
    await importZip(zip());
    await see('Replace “Dummy Add”?');
    await page.getByRole('button', { name: 'Cancel' }).click();
    await see('Nothing was changed.');

    await server.addDraft({ title: 'New version' });
    await open('/problems');
    await see('1 problem, 1 draft');
    await page.getByRole('link', { name: 'New version' }).click();
    await see('replaces the published version');
    await page.getByRole('button', { name: 'Discard draft' }).click();
    await page.getByRole('button', { name: 'Discard', exact: true }).click();
    await see(/^1 problem$/);
  });

  test('filters use the categories of the problems', async () => {
    await server.addDraft({ id: 'one', title: 'First', category: 'Alpha', difficulty: 'Hard' });
    await server.addDraft({ id: 'two', title: 'Second', category: 'Beta' });
    await open('/problems');
    await see('0 problems, 2 drafts');
    expect(await page.getByRole('group', { name: 'Category' }).getByRole('button').allTextContents()).toEqual(['All', 'Alpha', 'Beta']);
    await page.getByRole('button', { name: 'Beta' }).click();
    await see('1 of 2 shown');
    await page.getByLabel('Difficulty').selectOption('Hard');
    await see('Active filters: Beta, Hard.');
    await page.getByRole('button', { name: 'Clear filters' }).click();
    await page.getByLabel('Search problems').fill(' FIRST ');
    await see('1 of 2 shown');
  });
});
