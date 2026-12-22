import { beforeEach, expect, test } from 'vitest';
import type { WorkspaceView } from '../../server/api-types.ts';
import { parseProblem } from '../../server/problems/format.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { describePages, open, page, received, see, server } from './browser.ts';

const { problem } = parseProblem(new Map(Object.entries(dummyFiles())));
const solution = (stage: number) => problem!.stages[stage - 1]!.solution;
const MOD = process.platform === 'darwin' ? 'Meta' : 'Control';

const tab = (name: string) => page.getByRole('button', { name, exact: true });
/** Replaces the text of the open file by typing into the editor. */
const write = async (text: string) => {
  await page.locator('.monaco-editor .view-lines').click();
  await page.keyboard.press(`${MOD}+A`);
  await page.keyboard.insertText(text);
};
const openFile = (name: string) => page.locator('.file-tree button', { hasText: name }).click();
const saved = async (path: string) => (await (await fetch(`http://localhost:${server.port}/api/problems/dummy-add`)).json() as WorkspaceView).files.find((f) => f.path === path)!.content;

/** Colours of code that are not in the palette of the current theme, and a note if the code has too few colours. */
const unknownColors = (selector: string) => page.locator(selector).evaluateAll((all) => {
  const probe = document.body.appendChild(document.createElement('i'));
  const palette = ['text', 'code-keyword', 'code-type', 'code-function', 'code-string', 'code-number', 'code-comment'].map((name) => {
    probe.style.color = `var(--${name})`;
    return getComputedStyle(probe).color;
  });
  probe.remove();
  const used = [...new Set(all.filter((e) => e.children.length === 0).map((e) => getComputedStyle(e).color))];
  return [...used.filter((c) => !palette.includes(c)), ...(used.length < 4 ? [`only ${used.length} colours`] : [])];
});

describePages('workspace', () => {
  beforeEach(async () => {
    await server.addDraft({});
    await server.store.publish('dummy-add');
  });

  test('the light theme changes the page and all code, and is remembered', async () => {
    const background = (selector: string) => page.locator(selector).first().evaluate((e) => getComputedStyle(e).backgroundColor);
    await open('/problems/dummy-add');
    await see('// TODO');
    const dark = [await background('body'), await background('.monaco-editor')];
    expect(dark[0]).toBe(dark[1]);
    await tab('Solution').click();
    await tab('Show solution').click();
    await page.locator('.ask-solution .primary').click();
    await page.locator('.solution-code span').first().waitFor();

    await page.getByRole('button', { name: 'Use the light theme' }).click();
    const light = await background('body');
    expect(light).not.toBe(dark[0]);
    await expect.poll(() => background('.monaco-editor')).toBe(light);
    // The editor draws its lines again a moment later.
    await expect.poll(() => unknownColors('.view-lines span')).toEqual([]);
    await expect.poll(() => unknownColors('.solution-code span')).toEqual([]);

    await page.reload();
    await see('// TODO');
    expect([await background('body'), await background('.monaco-editor')]).toEqual([light, light]);
    await page.getByRole('button', { name: 'Use the dark theme' }).click();
    expect(await background('body')).toBe(dark[0]);
  });

  test('from the first look to solved', async () => {
    await open('/problems');
    await page.getByRole('link', { name: 'Dummy Add' }).click();
    await see('Build a tiny library that adds numbers.');
    await see('Stage 2. Pass stage 1 to reveal it.');
    await see('Not run yet. Run checks these 2 visible tests. Submit checks all 3 tests of the stage.');
    await see('// TODO');
    await expect.poll(() => unknownColors('.view-lines span')).toEqual([]);

    await page.keyboard.press('Control+Enter');
    await see('2 failed, 0 passed, 2 visible tests.');
    await see('CHECK_EQ(add(2, 3), 5);');
    await see('≠ 0');

    await write('#include "add.h"\n\nNumber add(Number a, Number b) {\n    return a + c;\n}\n');
    await page.getByRole('button', { name: /^Run/ }).click();
    await page.getByRole('button', { name: 'src/add.cpp:4:16' }).click();
    await page.locator('.error-number').waitFor({ state: 'attached' });
    await tab('Tests').click();
    await see('No tests were run because the build failed.');

    // Nothing of the next stage or the hidden tests has reached the browser.
    for (const secret of ['adds_negative_numbers', 'add_all', 'Add a list of numbers', 'has an operator', 'return a + b'])
      expect(received).not.toContain(secret);

    await write(solution(1)['src/add.cpp']!);
    await page.keyboard.press('Control+Shift+Enter');
    await see('ASan and UBSan');
    await see('Stage 1 passed');
    await see('Stage 2 is unlocked: Add a list of numbers.');
    await see('3 of 3 passed.');
    await see('returns the sum of all numbers');
    // The code carries over.
    await see('return a + b;');

    await write(solution(2)['src/add.cpp']!);
    await openFile('add.h');
    await write(solution(2)['include/add.h']!);
    await page.getByRole('button', { name: /^Submit/ }).click();
    await see('All 2 stages completed');
    await see('Dummy Add is marked as solved.');
    await tab('Benchmark').click();
    await see('100,000 lists of 100 numbers. There is no earlier result to compare with.');
    await page.getByRole('link', { name: 'Problems' }).first().click();
    await page.locator('td', { hasText: 'Solved' }).waitFor();

    // The history of real submissions: a run is not one of them.
    await page.getByRole('link', { name: 'Submissions' }).click();
    await see('2 submissions');
    await page.getByRole('link', { name: 'Open submission 2' }).click();
    await see('Number add_all(const std::vector<Number>& numbers) {');
    await see(/ops\/s$/);
    await tab('Diff').click();
    await see('6 added, 0 removed since #1');
    await tab('include/add.h').click();
    await see('1 added, 0 removed since #1');
    await page.getByRole('link', { name: 'Dashboard' }).click();
    await see('of 1 problem solved');
    await see('No C++ problem is in progress.');
    await see('Solved Dummy Add');
  });

  test('code and notes are saved without a button', async () => {
    await open('/problems/dummy-add');
    await see('// TODO');
    await write('// first');
    await expect.poll(() => saved('src/add.cpp')).toBe('// first');
    // Leaving right after typing keeps the last change too.
    await write('// second');
    await page.getByRole('link', { name: 'Problems' }).first().click();
    await page.getByRole('link', { name: 'Dummy Add' }).click();
    await see('// second');
    await write('// third');
    await page.reload();
    await see('// third');

    await openFile('types.h');
    await see('Read-only');
    await page.locator('.monaco-editor .view-lines').click();
    await page.keyboard.type('x');
    await see('using Number = long long;');
    await openFile('visible_tests.cpp');
    await see('TEST(adds_small_numbers)');

    await tab('Notes').click();
    await page.locator('.notes-text').fill('remember this');
    await tab('Add class').click();
    await page.getByLabel('Class name').fill('Book');
    await tab('Add class').click();
    await page.getByLabel('Class name').fill('Policy');
    const [book, policy] = [page.locator('.diagram').getByRole('button', { name: 'Book' }), page.locator('.diagram').getByRole('button', { name: 'Policy' })];
    const box = (await policy.boundingBox())!;
    await page.mouse.move(box.x + 60, box.y + 10);
    await page.mouse.down();
    await page.mouse.move(box.x + 100, box.y + 110, { steps: 4 });
    await page.mouse.up();
    await tab('Inheritance').click();
    await see('Select the derived class.');
    await book.click({ position: { x: 5, y: 5 } });
    await see('Now select the base class.');
    await policy.click();
    await expect.poll(() => page.locator('.diagram g').count()).toBe(1);
    await page.waitForResponse((r) => r.url().endsWith('/notes'));
    await page.reload();
    await tab('Notes').click();
    expect(await page.locator('.notes-text').inputValue()).toBe('remember this');
    expect(await page.locator('.diagram g').count()).toBe(1);
    await policy.click();
    await page.keyboard.press('Delete');
    expect([await page.locator('.diagram-class').count(), await page.locator('.diagram g').count()]).toEqual([1, 0]);
  });

  test('hints come one at a time, and the solution after a question', async () => {
    await open('/problems/dummy-add');
    await tab('Hints').click();
    await see('Stage 1 hints: 0 of 2 shown');
    await tab('Show hint 1').click();
    await see('C++ has an operator for this.');
    expect(received).not.toContain('It is `+`');
    await tab('Show hint 2').click();
    await see('Stage 1 hints: 2 of 2 shown');

    await tab('Solution').click();
    await tab('Show solution').click();
    await see('Show the solution for stage 1?');
    expect(received).not.toContain('return a + b');
    await tab('Show solution').click();
    await tab('src/add.cpp').click();
    await see('return a + b;');
    await tab('Hide').click();
    await see('The solution is hidden while you work on this stage.');
  });

  test('a run goes on when the page is reloaded, and no introduction leaves no space', async () => {
    const { description: _, ...rest } = dummyManifest();
    await server.addDraft({ ...rest, description: undefined });
    await server.store.publish('dummy-add');
    await open('/problems/dummy-add');
    await see('// TODO');
    const top = async (selector: string) => (await page.locator(selector).first().boundingBox())!.y;
    expect(await top('.stage')).toBe(await top('.panel-body') + 16);
    await page.getByRole('button', { name: /^Submit/ }).click();
    await see('Submit in progress');
    await page.reload();
    await see(/^Submit, finished in/);
    await see('3 failed, 0 passed, 3 tests.');
    expect(received).not.toContain('CHECK_SUM(-2');
  });
});
