// Prepares Python for the problems: npm run setup-python
// Everything goes into one folder in the data folder. The Python of the computer does not change.
import { spawn } from 'node:child_process';
import { existsSync } from 'node:fs';
import { mkdir } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { pythonDir } from '../paths.ts';
import { detectPython, findBasePython, probePython, REQUIREMENTS } from './python.ts';

/** Shows the output of the program while it runs. */
const run = (command: string, args: string[]): Promise<boolean> => new Promise((resolve) => {
  const child = spawn(command, args, { stdio: ['ignore', 'inherit', 'inherit'] });
  child.on('error', (error) => { console.error(error.message); resolve(false); });
  child.on('close', (code) => resolve(code === 0));
});

async function main(): Promise<number> {
  const folder = pythonDir();
  const done = (found: { version: string; packages: string }): number => {
    console.log(`Python problems are ready: ${found.version}, ${found.packages}\nFolder: ${folder}`);
    if (process.env.QDP_PYTHON) console.log(`Note: QDP_PYTHON is set, so the app uses "${process.env.QDP_PYTHON}" and not this folder.`);
    return 0;
  };
  const before = existsSync(folder) ? await detectPython('', folder) : null;
  if (before?.ok) return done(before.python);
  // "venv --clear" empties the folder, so it must really be an old environment.
  if (existsSync(folder) && !existsSync(join(folder, 'pyvenv.cfg'))) {
    console.error(`${folder} exists, but it is not a Python environment. Nothing was changed. Move this folder away and try again.`);
    return 1;
  }

  const base = await findBasePython();
  if (!base.ok) {
    console.error(base.message);
    return 1;
  }
  console.log(`Using ${base.python.version} (${base.python.command})\nCreating ${folder}`);
  await mkdir(dirname(folder), { recursive: true });
  if (!await run(base.python.command, ['-I', '-m', 'venv', '--clear', folder])) {
    console.error('\nThe Python environment could not be created. The message above says why.');
    return 1;
  }
  console.log('Installing NumPy and pandas. This needs the internet once.');
  // Only finished packages: building them here would need compilers and a lot of time.
  if (!await run(join(folder, 'bin/python'), ['-I', '-m', 'pip', 'install', '--disable-pip-version-check', '--no-input', '--only-binary', ':all:', '-r', REQUIREMENTS])) {
    console.error('\nThe packages could not be installed. The message above says why. Run this command again to continue.');
    return 1;
  }
  const after = await probePython(join(folder, 'bin/python'));
  if (typeof after !== 'string') return done(after);
  console.error(`\nThe new environment does not work: ${after || 'its Python does not start'}.`);
  return 1;
}

main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 1;
});
