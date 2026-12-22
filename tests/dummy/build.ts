// npm run dummy-zip: writes zips for manual checks to build/.
import { mkdirSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dummyFiles, dummyManifest } from './problem.ts';
import { zipFiles } from './zip-writer.ts';

const good = dummyFiles();

const changed = { ...good, 'problem.json': JSON.stringify({ ...dummyManifest(), title: 'Dummy Add, version 2' }, null, 2) };

const failing = { ...good };
failing['stages/02/solution/src/add.cpp'] = failing['stages/02/solution/src/add.cpp']!.replace('sum = 0', 'sum = 1');

const invalid: Record<string, string> = {
  ...good,
  'problem.json': JSON.stringify({ ...dummyManifest(), id: 'Dummy Add', difficulty: 'Trivial' }, null, 2),
  'stages/01/tests/visble.cpp': good['stages/01/tests/visible.cpp']!,
  '../outside.h': '// tries to leave the folder',
};
delete invalid['stages/01/tests/visible.cpp'];

const folder = fileURLToPath(new URL('../../build/', import.meta.url));
mkdirSync(folder, { recursive: true });
for (const [name, files, note] of [
  ['dummy.zip', good, 'imports without problems'],
  ['dummy-v2.zip', changed, 'same id, new title: asks to replace'],
  ['dummy-failing.zip', failing, 'the solution of stage 2 is wrong'],
  ['dummy-invalid.zip', invalid, 'several mistakes in the files'],
] as const) {
  writeFileSync(folder + name, zipFiles(files, 'dummy-add/'));
  console.log(`build/${name.padEnd(18)} ${note}`);
}
