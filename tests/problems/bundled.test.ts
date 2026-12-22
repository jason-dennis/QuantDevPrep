import { execFile } from 'node:child_process';
import { mkdir, mkdtemp, readdir, readFile, rm, symlink, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { afterAll, expect, test } from 'vitest';
import { openDatabase } from '../../server/db.ts';
import { loadBundled } from '../../server/problems/bundled.ts';
import { parseProblem } from '../../server/problems/format.ts';
import { ProblemStore } from '../../server/problems/store.ts';
import { dummyFiles, dummyManifest } from '../dummy/problem.ts';
import { pythonFiles, pythonManifest } from '../dummy/python-problem.ts';
import { hasPackages } from '../python.ts';
import { zipFiles } from '../dummy/zip-writer.ts';

const folders: string[] = [];
afterAll(async () => { for (const f of folders) await rm(f, { recursive: true, force: true }); });
const temp = async (): Promise<string> => {
  const folder = await mkdtemp(join(tmpdir(), 'quantdevprep-bundled-'));
  folders.push(folder);
  return folder;
};

const dummy = (change: object = {}): Record<string, string> =>
  ({ ...dummyFiles(), 'problem.json': JSON.stringify({ ...dummyManifest(), ...change }) });
const broken = (): Record<string, string> => {
  const files = dummy({ id: 'broken' });
  files['stages/01/solution/src/add.cpp'] = files['stages/01/solution/src/add.cpp']!.replace('a + b', 'a - b');
  return files;
};
async function put(root: string, name: string, files: Record<string, string>): Promise<void> {
  for (const [path, text] of Object.entries(files)) {
    await mkdir(dirname(join(root, name, path)), { recursive: true });
    await writeFile(join(root, name, path), text);
  }
}

test('valid folders are loaded, the others are skipped with the reason', async () => {
  const root = await temp();
  await writeFile(join(root, 'README.md'), 'Not a problem.');
  await put(root, 'dummy-add', dummy());
  await put(root, 'other-name', dummy());
  await put(root, 'incomplete', { 'problem.json': JSON.stringify(dummyManifest()) });
  await put(root, '.new-1', { 'problem.json': '{}' });
  await put(root, 'linked', dummy({ id: 'linked' }));
  await rm(join(root, 'linked/stages/01/hints/2.md'));
  await symlink('1.md', join(root, 'linked/stages/01/hints/2.md'));
  await put(root, 'binary', dummy({ id: 'binary' }));
  await writeFile(join(root, 'binary/stages/01/description.md'), Buffer.from([0xff, 0xfe]));

  const { problems, skipped } = await loadBundled(root);
  expect([...problems.keys()]).toEqual(['dummy-add']);
  expect(skipped.map((s) => s.folder)).toEqual(['binary', 'incomplete', 'linked', 'other-name']);
  const why = Object.fromEntries(skipped.map((s) => [s.folder, s.issues]));
  expect(why['binary']).toContainEqual({ path: 'stages/01/description.md', message: 'This is not a UTF-8 text file.' });
  expect(why['incomplete']).toContainEqual({ path: 'stages/01/description.md', message: 'This file is missing.' });
  expect(why['linked']).toContainEqual({ path: 'stages/01/hints/2.md', message: 'Only normal files and folders are allowed.' });
  expect(why['other-name']![0]!.message).toContain('the folder is named "other-name"');
  expect(await loadBundled(join(root, 'missing'))).toEqual({ problems: new Map(), skipped: [] });
});

test('an imported version is used instead of the bundled one', async () => {
  const [root, dataDir] = [await temp(), await temp()];
  await put(root, 'dummy-add', dummy());
  await put(root, 'second', dummy({ id: 'second', title: 'Another' }));
  const db = openDatabase(dataDir);
  const store = new ProblemStore(dataDir, db, (await loadBundled(root)).problems);
  await store.open();
  const titles = async () => (await store.list('problems')).problems.map((p) => p.manifest.title);
  expect(await titles()).toEqual(['Another', 'Dummy Add']);
  expect((await store.list('drafts')).problems).toEqual([]);
  expect(store.usesBundled('dummy-add')).toBe(true);
  expect(store.has('drafts', 'dummy-add')).toBe(false);
  expect(await readdir(join(dataDir, 'problems'))).toEqual([]);

  const files = new Map(Object.entries(dummy({ title: 'My version' })));
  await store.saveDraft(parseProblem(files).problem!, files, { verifiedAt: '', compiler: '', notChecked: [], stages: [] });
  expect(await titles()).toEqual(['Another', 'Dummy Add']);
  await store.publish('dummy-add');
  expect(await titles()).toEqual(['Another', 'My version']);
  expect((await store.load('problems', 'dummy-add'))!.manifest.title).toBe('My version');
  expect(store.usesBundled('dummy-add')).toBe(false);
  // The repository did not change.
  expect(JSON.parse(await readFile(join(root, 'dummy-add/problem.json'), 'utf8'))).toMatchObject({ title: 'Dummy Add' });
  db.close();
});

/** Runs a command of package.json on its own problems folder. */
function command(script: string, root: string, args: string[], answer = '', extra: NodeJS.ProcessEnv = {}): Promise<{ code: number; output: string }> {
  return new Promise((resolve) => {
    const child = execFile(process.execPath, ['--import', 'tsx', `server/problems/${script}`, ...args],
      { env: { ...process.env, QDP_PROBLEMS_DIR: root, ...extra } },
      (error, stdout, stderr) => resolve({ code: error ? Number(error.code) : 0, output: stdout + stderr }));
    child.stdin!.end(answer);
  });
}

test('add-problem checks, verifies and asks before it replaces', async () => {
  const [root, zips] = [await temp(), await temp()];
  const zip = async (name: string, files: Record<string, string>): Promise<string> => {
    await writeFile(join(zips, name), zipFiles(files, 'wrapper/'));
    return join(zips, name);
  };
  const add = (file: string, answer?: string) => command('add-cli.ts', root, [file], answer);
  const title = async () => (JSON.parse(await readFile(join(root, 'dummy-add/problem.json'), 'utf8')) as { title: string }).title;

  const invalid = await add(await zip('invalid.zip', { 'problem.json': '{}' }));
  expect(invalid).toMatchObject({ code: 1, output: expect.stringContaining('Invalid zip. No code was run.') });
  const failing = await add(await zip('failing.zip', broken()));
  expect(failing).toMatchObject({ code: 1, output: expect.stringContaining('Verification failed in stage 1') });
  expect(await readdir(root)).toEqual([]);

  expect(await add(await zip('good.zip', dummy()))).toMatchObject({ code: 0, output: expect.stringContaining('Added') });
  const { problems } = await loadBundled(root);
  expect([...problems.keys()]).toEqual(['dummy-add']);
  await writeFile(join(root, 'dummy-add/old-file.txt'), '');

  const second = await zip('second.zip', dummy({ title: 'Version 2' }));
  for (const answer of ['n\n', '']) {
    expect(await add(second, answer)).toMatchObject({ code: 1, output: expect.stringContaining('Cancelled') });
    expect(await title()).toBe('Dummy Add');
  }
  expect(await add(second, 'y\n')).toMatchObject({ code: 0, output: expect.stringContaining('Replaced') });
  expect(await title()).toBe('Version 2');
  // Nothing of the old version and no temporary folder is left.
  expect(await readdir(root)).toEqual(['dummy-add']);
  expect(await readdir(join(root, 'dummy-add'))).not.toContain('old-file.txt');
});

test('check-problems verifies all problems or the given ones', async () => {
  const root = await temp();
  expect(await command('check-cli.ts', root, [])).toMatchObject({ code: 0, output: expect.stringContaining('There are no problems') });
  await put(root, 'dummy-add', dummy());
  await put(root, 'broken', broken());
  await put(root, 'incomplete', { 'problem.json': '{}' });

  const [all, one, unknown] = await Promise.all([
    command('check-cli.ts', root, []), command('check-cli.ts', root, ['dummy-add']), command('check-cli.ts', root, ['nothing']),
  ]);
  expect(all.code).toBe(1);
  expect(all.output).toMatch(/passed {2}dummy-add/);
  expect(all.output).toMatch(/FAILED {2}broken .*stage 1, Add two numbers: .*adds_small_numbers/);
  expect(all.output).toMatch(/FAILED {2}incomplete .*invalid format/);
  expect(all.output).toContain('3 checked, 1 passed, 2 failed: broken, incomplete');
  expect(one).toMatchObject({ code: 0, output: expect.stringContaining('1 checked, 1 passed, 0 failed') });
  expect(unknown).toMatchObject({ code: 2, output: expect.stringContaining('Not found') });
});

test('check-problems checks each language with its own tools', async () => {
  const root = await temp();
  await put(root, 'dummy-add', dummy());
  await put(root, 'dummy-basket', pythonFiles());
  const [noPython, noCompiler, both] = await Promise.all([
    command('check-cli.ts', root, [], '', { QDP_PYTHON: '/nothing' }), command('check-cli.ts', root, [], '', { QDP_CXX: '/nothing' }),
    command('check-cli.ts', root, []),
  ]);
  expect(noPython).toMatchObject({ code: 2, output: expect.stringMatching(/passed {2}dummy-add[\s\S]*NOT CHECKED {2}dummy-basket[\s\S]*1 checked, 1 passed, 0 failed/) });
  expect(noCompiler.output).toContain('NOT CHECKED  dummy-add');
  if (!hasPackages) return;
  expect(noCompiler).toMatchObject({ code: 2, output: expect.stringMatching(/passed {2}dummy-basket/) });
  expect(both).toMatchObject({ code: 0, output: expect.stringContaining('2 checked, 2 passed, 0 failed') });
});

test('add-problem never replaces a problem with one in another language', async () => {
  const [root, zips] = [await temp(), await temp()];
  await put(root, 'dummy-add', dummy());
  await writeFile(join(zips, 'a.zip'), zipFiles({ ...pythonFiles(), 'problem.json': JSON.stringify({ ...pythonManifest(), id: 'dummy-add' }) }));
  expect(await command('add-cli.ts', root, [join(zips, 'a.zip')], 'y\n')).toMatchObject({ code: 1, output: expect.stringContaining('is a C++ problem. A problem cannot change its language') });
  expect((await loadBundled(root)).problems.get('dummy-add')!.manifest.language).toBe('cpp');
});
