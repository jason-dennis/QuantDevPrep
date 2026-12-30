import { chromium, type Browser, type Page } from 'playwright-core';
import { afterAll, afterEach, beforeAll, beforeEach, describe, expect } from 'vitest';
import type { LoadedChallenges } from '../../server/challenges/load.ts';
import type { PythonResult } from '../../server/runner/python.ts';
import { detectToolchain, type ToolchainResult } from '../../server/runner/toolchain.ts';
import { findPython } from '../python.ts';
import { testServer, type MoreContent } from '../helpers.ts';

const executablePath = process.env.QDP_TEST_CHROME;
const browser: Browser | null = await chromium.launch(executablePath ? { executablePath } : { channel: 'chrome' }).catch(() => null);
if (!browser) console.warn('Browser tests are skipped, because Chrome was not found.');

export let page: Page;
export let server: Awaited<ReturnType<typeof testServer>>;
/** Tests can take Python away. */
export const withoutPython = (message: string): void => { pythonAnswer = () => Promise.resolve({ ok: false, message }); };
/** For a test in which the server refuses exactly one input. Chrome reports that as an error. */
export const expectOneRefusal = (): void => { refusals = 1; };
let refusals = 0;
let pythonAnswer: () => Promise<PythonResult> = findPython;
/** Every answer of the API, for checking what reached the browser. */
export let received: string;

export const open = (path: string) => page.goto(`http://localhost:${server.port}${path}`);
export const see = (text: string | RegExp) => page.getByText(text).first().waitFor({ timeout: 90_000 });

/** Tests with a fresh server, data folder and browser profile each. */
export function describePages(name: string, tests: () => void, challenges?: LoadedChallenges, more?: MoreContent): void {
  describe.skipIf(!browser)(name, () => {
    let toolchain: Promise<ToolchainResult>;
    let problems: string[];
    beforeAll(() => { toolchain = detectToolchain(); });
    afterAll(async () => {
      await browser!.close();
      await toolchain; // or its temporary folder stays behind
    });
    beforeEach(async () => {
      pythonAnswer = findPython;
      server = await testServer(toolchain, undefined, () => pythonAnswer(), challenges, more);
      await server.app.listen({ port: server.port, host: '127.0.0.1' });
      const context = await browser!.newContext({ viewport: { width: 1440, height: 900 } });
      problems = [];
      refusals = 0;
      received = '';
      page = await context.newPage();
      page.setDefaultTimeout(10_000);
      // No network apart from the app itself: it has to work offline.
      page.on('request', (r) => { if (!/^(data:|blob:|http:\/\/localhost:)/.test(r.url())) problems.push(`Outside request: ${r.url()}`); });
      page.on('response', (r) => { if (r.url().includes('/api/')) void r.text().then((t) => { received += t; }, () => undefined); });
      page.on('pageerror', (e) => problems.push(e.message));
      page.on('console', (m) => { if (m.type() === 'error' && !(m.text().includes('status of 400') && refusals-- > 0)) problems.push(m.text()); });
    });
    afterEach(async () => {
      await page.context().close();
      await server.close();
      expect(problems).toEqual([]);
    });
    tests();
  });
}
