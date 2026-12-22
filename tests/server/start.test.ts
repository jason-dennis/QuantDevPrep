import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { existsSync } from 'node:fs';
import { mkdir, mkdtemp, readdir, rm, writeFile } from 'node:fs/promises';
import { createServer } from 'node:net';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterEach, beforeEach, expect, test } from 'vitest';
import { dummyFiles } from '../dummy/problem.ts';
import { freePort } from '../helpers.ts';

let folder: string;
beforeEach(async () => { folder = await mkdtemp(join(tmpdir(), 'quantdevprep-start-')); });
afterEach(() => rm(folder, { recursive: true, force: true }));

/** Starts the real program with its own data and temp folders. */
async function start(port: number) {
  const temp = await mkdtemp(join(folder, 'temp-'));
  const child = spawn(process.execPath, ['--import', 'tsx', 'server/main.ts'], {
    env: { ...process.env, QDP_PORT: String(port), QDP_DATA_DIR: join(folder, 'data'), QDP_PROBLEMS_DIR: join(folder, 'bundled'), TMPDIR: temp }, stdio: 'pipe',
  });
  let output = '';
  for (const stream of [child.stdout, child.stderr]) stream.on('data', (chunk: Buffer) => { output += chunk.toString(); });
  const ended = once(child, 'close');
  const leftovers = async () => (await readdir(temp)).filter((name) => name.startsWith('quantdevprep-'));
  return { child, ended, leftovers, output: () => output };
}

// The web app is built by "npm test", not by a plain "vitest".
test.skipIf(!existsSync('dist/index.html'))('stopping during the compiler check leaves nothing behind', async () => {
  const app = await start(await freePort());
  await expect.poll(app.leftovers, { timeout: 30_000 }).toHaveLength(1);
  await expect.poll(app.output, { timeout: 30_000 }).toContain('is running at http://localhost:');
  app.child.kill('SIGINT');
  expect((await app.ended)[0]).toBe(0);
  expect(await app.leftovers()).toEqual([]);
});

test.skipIf(!existsSync('dist/index.html'))('bundled problems are published at startup, and invalid ones are reported', async () => {
  for (const [path, text] of Object.entries({ ...dummyFiles(), '../README.md': 'Ignored.', '../wrong/problem.json': '{}' })) {
    const file = join(folder, 'bundled/dummy-add', path);
    await mkdir(dirname(file), { recursive: true });
    await writeFile(file, text);
  }
  const port = await freePort();
  const app = await start(port);
  await expect.poll(app.output, { timeout: 30_000 }).toContain('is not valid');
  expect(app.output()).toContain('Bundled problems: 1');
  expect(app.output()).toContain(`Skipped ${join(folder, 'bundled/wrong')}`);
  expect(app.output()).toContain('problem.json: "title" must be');
  expect(app.output()).not.toContain('README');
  const list = await (await fetch(`http://localhost:${port}/api/problems`)).json();
  expect(list).toMatchObject({ problems: [{ id: 'dummy-add', status: 'Not started' }], errors: [] });
  app.child.kill('SIGINT');
  await app.ended;
});

test.skipIf(!existsSync('dist/index.html'))('says so when the port is in use', async () => {
  const other = createServer().listen(0, '127.0.0.1');
  await once(other, 'listening');
  const app = await start((other.address() as { port: number }).port);
  expect((await app.ended)[0]).toBe(1);
  other.close();
  expect(app.output()).toContain('is already in use');
  expect(await app.leftovers()).toEqual([]);
});
