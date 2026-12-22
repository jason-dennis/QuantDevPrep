import { mkdtempSync, realpathSync, rmSync } from 'node:fs';
import { rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { killAllProcesses } from './process.ts';

const folders = new Set<string>();

// Also cleans up if the app is stopped in the middle of a job.
process.on('exit', () => {
  killAllProcesses();
  for (const folder of folders) {
    try { rmSync(folder, { recursive: true, force: true, maxRetries: 3 }); } catch { /* the system cleans its temp folder */ }
  }
});

/** Not async, so that the app cannot stop between creating and remembering the folder. */
export function makeTempFolder(name: string): string {
  const folder = realpathSync(mkdtempSync(join(tmpdir(), `quantdevprep-${name}-`)));
  folders.add(folder);
  return folder;
}

export async function removeTempFolder(folder: string): Promise<void> {
  await rm(folder, { recursive: true, force: true });
  folders.delete(folder);
}
