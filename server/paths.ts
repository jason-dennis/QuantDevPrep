import { homedir } from 'node:os';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

/** ~/.quantdevprep, unless QDP_DATA_DIR says otherwise (used by the tests). */
export function defaultDataDir(): string {
  return process.env.QDP_DATA_DIR ? resolve(process.env.QDP_DATA_DIR) : join(homedir(), '.quantdevprep');
}

/** The virtual environment for Python problems, made by npm run setup-python. */
export const pythonDir = (): string => join(defaultDataDir(), 'python');

/** The problems of the repository, unless QDP_PROBLEMS_DIR says otherwise (used by the tests). */
export function bundledDir(): string {
  return process.env.QDP_PROBLEMS_DIR ? resolve(process.env.QDP_PROBLEMS_DIR) : fileURLToPath(new URL('../problems', import.meta.url));
}

/** The trading challenges of the repository, unless QDP_CHALLENGES_DIR says otherwise (used by the tests). */
export function challengesDir(): string {
  return process.env.QDP_CHALLENGES_DIR ? resolve(process.env.QDP_CHALLENGES_DIR) : fileURLToPath(new URL('../challenges', import.meta.url));
}
