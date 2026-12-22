import { expect, test } from 'vitest';
import type { WorkspaceView } from '../../server/api-types.ts';
import { pythonFiles } from '../dummy/python-problem.ts';
import { zipFiles } from '../dummy/zip-writer.ts';
import { addSubmission } from '../helpers.ts';
import { python } from '../python.ts';
import { describePages, open, page, see, server, withoutPython } from './browser.ts';

const button = (name: string) => page.getByRole('button', { name, exact: true });
const titles = () => page.locator('.group-name, .problem-title').allTextContents();

describePages('Python in the browser', () => {
  test('the problem list and the dashboard have two sides', async () => {
    await server.addDraft({});
    await server.store.publish('dummy-add');
    await server.addPythonDraft();
    await server.store.publish('dummy-basket');
    addSubmission(server.db);
    addSubmission(server.db, { id: 'dummy-basket', title: 'Dummy Basket', language: 'python' });

    await open('/problems');
    await see(/^1 problem$/);
    expect(await titles()).toEqual(['Test Only', 'Dummy Add']);
    await page.getByLabel('Search problems').fill('nothing');
    await see('No problems match these filters');
    await button('Python').click();
    // The other side has its own filters and categories.
    await expect.poll(titles).toEqual(['Python Test Only', 'Dummy Basket']);
    expect(await page.getByRole('group', { name: 'Category' }).getByRole('button').allTextContents()).toEqual(['All', 'Python Test Only']);
    await button('C++').click();
    expect(await page.getByLabel('Search problems').inputValue()).toBe('nothing');
    await button('Python').click();

    await page.getByRole('link', { name: 'Dashboard' }).click();
    await see('of 1 problem solved');
    expect(await page.locator('main').innerText()).not.toContain('Dummy Add');
    await page.reload(); // the choice is remembered
    await see('Python Test Only');
    await button('C++').click();
    await page.getByRole('cell', { name: 'Test Only', exact: true }).or(page.getByRole('rowheader', { name: 'Test Only', exact: true })).waitFor();
    expect(await page.locator('main').innerText()).not.toContain('Dummy Basket');
  });

  test('a long problem list scrolls, and the page around it does not', async () => {
    for (let i = 0; i < 20; i++) {
      await server.addPythonDraft({ id: `p-${i}`, title: `Problem ${i}`, category: `Category ${i}` });
      await server.store.publish(`p-${i}`);
    }
    await open('/problems');
    await button('Python').click();
    await see(/^20 problems$/);
    const extra = (selector: string) => page.locator(selector).first().evaluate((e) => e.scrollHeight - e.clientHeight);
    expect(await extra('html')).toBe(0);
    expect(await extra('.scroll')).toBeGreaterThan(500);
  });

  test('the history shows the language, and no sanitizers or benchmark for Python', async () => {
    addSubmission(server.db);
    addSubmission(server.db, { id: 'dummy-basket', title: 'Dummy Basket', language: 'python', files: { 'basket.py': 'def count(names):\n    return 0\n' } });
    await open('/submissions');
    await see('2 submissions');
    const cells = async (row: number) => (await page.locator('tbody tr').nth(row).locator('td, th').allInnerTexts()).map((t) => t.trim());
    expect((await cells(0)).filter((_, i) => i !== 4)).toEqual(['2', 'Dummy Basket', 'Python', '1', 'Passed', '1/1', '', '', '']);
    expect((await cells(1)).filter((_, i) => i !== 4)).toEqual(['1', 'Dummy Add', 'C++', '1', 'Passed', '1/1', 'Clean', '–', '–']);
    await page.getByRole('link', { name: 'Open submission 2' }).click();
    await page.getByRole('complementary', { name: 'Results' }).waitFor();
    expect(await page.getByRole('complementary', { name: 'Results' }).innerText()).not.toMatch(/Sanitizer|Benchmark|ASan/);
    // "def" has the colour of a keyword.
    const color = (selector: string) => page.locator(selector).first().evaluate((e) => getComputedStyle(e).color);
    await expect.poll(() => page.locator('.code-line code span span', { hasText: /^def$/ }).count()).toBe(1);
    expect(await color('.code-line code span span')).not.toBe(await color('body'));
  });

  test.skipIf(!python)('import, edit with 4 spaces, syntax check and submit', async () => {
    await open('/add');
    await page.locator('input[type=file]').setInputFiles({ name: 'p.zip', mimeType: 'application/zip', buffer: zipFiles(pythonFiles()) });
    await see('is ready to publish');
    await page.getByRole('link', { name: 'Review and publish' }).click();
    await see('test_counts_fruit');
    expect(await page.locator('main').innerText()).not.toMatch(/ASan|Benchmark/);
    await button('Publish to my list').click();
    await button('Python').click();
    await page.getByRole('link', { name: 'Dummy Basket' }).click();

    await see('# TODO');
    expect(await page.locator('.result-tabs button').allInnerTexts()).toEqual(['Tests', 'Syntax check']);
    await page.locator('.monaco-editor .view-lines').click();
    await page.keyboard.press(`${process.platform === 'darwin' ? 'Meta' : 'Control'}+A`);
    // Typed at a human speed. Enter indents after a colon, and Tab is 4 spaces.
    await page.keyboard.type('def count(names):\nif names:\nreturn 0\n', { delay: 30 });
    await page.keyboard.press('Tab');
    const code = async () => (await (await fetch(`http://localhost:${server.port}/api/problems/dummy-basket`)).json() as WorkspaceView).files[0]!.content;
    await page.keyboard.type('x = = 1');
    await expect.poll(code, { timeout: 10_000 }).toBe('def count(names):\n    if names:\n        return 0\n            x = = 1');
    await button('Run Ctrl+Enter').click();
    await page.getByRole('button', { name: /basket\.py:4/ }).waitFor();
    await button('Tests').click();
    await see('No tests were run because of a syntax error.');

    await page.locator('.monaco-editor .view-lines').click();
    await page.keyboard.press(`${process.platform === 'darwin' ? 'Meta' : 'Control'}+A`);
    // Pasted code keeps its own indentation. The event does not touch the clipboard of the computer.
    const pasted = pythonFiles()['stages/01/solution/basket.py']!;
    await page.evaluate((text) => {
      const clipboardData = new DataTransfer();
      clipboardData.setData('text/plain', text);
      document.activeElement!.dispatchEvent(new ClipboardEvent('paste', { clipboardData, bubbles: true, cancelable: true }));
    }, pasted);
    await expect.poll(code, { timeout: 10_000 }).toBe(pasted);
    await button('Submit Ctrl+Shift+Enter').click();
    await see('Stage 1 passed');
    await button('Syntax check').click();
    await see(/No syntax errors\. Checked with Python 3\./);
    await page.getByRole('link', { name: 'Problems' }).last().click();
    await expect.poll(titles).toEqual(['Python Test Only', 'Dummy Basket']);
  });

  test('without Python, only the Python side says what to do', async () => {
    withoutPython('Run "npm run setup-python" first');
    await server.addPythonDraft();
    await server.store.publish('dummy-basket');
    await open('/problems');
    await see('No C++ problems yet');
    expect(await page.getByText('setup-python').count()).toBe(0);
    await button('Python').click();
    await see('Run "npm run setup-python" first');
    await page.getByRole('link', { name: 'Dummy Basket' }).click();
    await see('Run "npm run setup-python" first');
    await button('Run Ctrl+Enter').click();
    await page.locator('.result-text .error').waitFor();
  });
});
