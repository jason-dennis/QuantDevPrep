import { homedir } from 'node:os';
import { join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

/** ~/.quantdevprep, unless QDP_DATA_DIR says otherwise (used by the tests). */
export function defaultDataDir(): string {
  return process.env.QDP_DATA_DIR ? resolve(process.env.QDP_DATA_DIR) : join(homedir(), '.quantdevprep');
}

/** The problems of the repository, unless QDP_PROBLEMS_DIR says otherwise (used by the tests). */
export function bundledDir(): string {
  return process.env.QDP_PROBLEMS_DIR ? resolve(process.env.QDP_PROBLEMS_DIR) : fileURLToPath(new URL('../problems', import.meta.url));
}
