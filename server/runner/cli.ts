// Runs one folder of C++ from the command line, without the app:
//   npm run runner -- <folder> [--submit] [--json]
// The folder holds visible.cpp and optionally hidden.cpp, bench.cpp and
// support/. Everything else in it is the code under test.
import { stat } from 'node:fs/promises';
import { readFolder } from './folder.ts';
import { runJob } from './runner.ts';
import { detectToolchain } from './toolchain.ts';
import { formatResult } from './text.ts';

async function main(): Promise<number> {
  const args = process.argv.slice(2);
  const flags = new Set(args.filter((a) => a.startsWith('--')));
  const dir = args.find((a) => !a.startsWith('--'));
  if (!dir || !(await stat(dir).catch(() => null))?.isDirectory()) {
    console.error('Usage: npm run runner -- <folder> [--submit] [--json]');
    return 2;
  }
  const spec = await readFolder(dir);
  const found = await detectToolchain();
  if (!found.ok) {
    console.error(found.message);
    return 2;
  }
  const { toolchain } = found;
  const json = flags.has('--json');
  if (!json) {
    const has = Object.entries(toolchain.sanitizers).map(([n, ok]) => `${n} ${ok ? 'yes' : 'NOT AVAILABLE'}`);
    console.log(`${toolchain.command}: ${toolchain.version}\nSanitizers: ${has.join(', ')}, leaks ${toolchain.leaks ? 'yes' : 'no'}\n`);
  }
  const result = await runJob(spec, flags.has('--submit') ? 'submit' : 'run', toolchain, (e) => {
    const count = e.total === undefined ? '' : ` ${e.done}/${e.total}`;
    if (!json) console.log(`  [${e.step}] ${e.state}${count}${e.note ? ` ${e.note}` : ''}`);
  });
  if (json) console.log(JSON.stringify(result, null, 2));
  else console.log(`\n${formatResult(result)}`);
  return result.passed ? 0 : 1;
}

// Exit through process.exit, so running test processes are killed as well.
for (const signal of ['SIGINT', 'SIGTERM'] as const) process.on(signal, () => process.exit(130));
main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 2;
});
