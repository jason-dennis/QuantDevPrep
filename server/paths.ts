import { homedir } from 'node:os';
import { join, resolve } from 'node:path';

/** ~/.quantdevprep, unless QDP_DATA_DIR says otherwise (used by the tests). */
export function defaultDataDir(): string {
  return process.env.QDP_DATA_DIR ? resolve(process.env.QDP_DATA_DIR) : join(homedir(), '.quantdevprep');
}
