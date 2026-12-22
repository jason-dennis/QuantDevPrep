import yauzl, { type Entry, type ZipFile } from 'yauzl';

/** One thing that is wrong with an import. `path` is empty for the zip itself. */
export interface Issue {
  path: string;
  message: string;
}

export const ZIP_LIMITS = {
  archiveBytes: 20 * 1024 * 1024,
  totalBytes: 50 * 1024 * 1024,
  fileBytes: 5 * 1024 * 1024,
  entries: 2000,
};

export type ProblemFiles = Map<string, string>;

const MB = 1024 * 1024;
const FILE_TYPE = 0o170000;

function openZip(data: Buffer): Promise<ZipFile> {
  return new Promise((resolve, reject) => {
    // Raw names, so that a bad name is reported instead of ending the read.
    yauzl.fromBuffer(data, { lazyEntries: true, decodeStrings: false }, (error, zip) =>
      error ? reject(error) : resolve(zip));
  });
}

function readEntries(zip: ZipFile, limit: number): Promise<Entry[]> {
  return new Promise((resolve, reject) => {
    const entries: Entry[] = [];
    zip.on('entry', (entry: Entry) => {
      entries.push(entry);
      if (entries.length > limit) resolve(entries);
      else zip.readEntry();
    });
    zip.on('end', () => resolve(entries));
    zip.on('error', reject);
    zip.readEntry();
  });
}

function readContent(zip: ZipFile, entry: Entry): Promise<Buffer> {
  return new Promise((resolve, reject) => {
    // yauzl fails if the data is longer than the size the entry declares.
    zip.openReadStream(entry, (error, stream) => {
      if (error) return reject(error);
      const chunks: Buffer[] = [];
      stream.on('data', (chunk: Buffer) => chunks.push(chunk));
      stream.on('end', () => resolve(Buffer.concat(chunks)));
      stream.on('error', reject);
    });
  });
}

/** Returns null if the data is not UTF-8. */
export function decode(data: Buffer): string | null {
  try {
    return new TextDecoder('utf-8', { fatal: true }).decode(data);
  } catch {
    return null;
  }
}

function unsafeName(name: string): string {
  if (name.startsWith('/') || /^[A-Za-z]:/.test(name)) return 'Absolute paths are not allowed.';
  if (name.includes('\\')) return 'Backslashes are not allowed in paths. Use "/".';
  if (/[\0-\x1f]/.test(name)) return 'Control characters are not allowed in paths.';
  const parts = name.replace(/\/$/, '').split('/');
  if (parts.includes('..')) return 'Paths that contain ".." are not allowed.';
  if (parts.includes('.') || parts.includes('')) return 'This path is not in its simplest form.';
  return '';
}

/** Files that macOS adds on its own. */
const ignored = (name: string): boolean =>
  name.split('/').some((part) => part === '__MACOSX' || part === '.DS_Store' || part.startsWith('._'));

function removeWrapper(files: ProblemFiles): ProblemFiles {
  if (files.has('problem.json')) return files;
  const folders = new Set([...files.keys()].map((name) => name.split('/')[0]));
  const [folder] = folders;
  if (folders.size !== 1 || !files.has(`${folder}/problem.json`)) return files;
  return new Map([...files].map(([name, text]) => [name.slice(folder!.length + 1), text]));
}

/** Reads a zip into memory. Nothing is written to disk and nothing is run. */
export async function readZip(data: Buffer): Promise<{ files: ProblemFiles; issues: Issue[] }> {
  const issues: Issue[] = [];
  const files: ProblemFiles = new Map();
  const stop = (message: string) => ({ files: new Map(), issues: [{ path: '', message }] });
  if (data.length > ZIP_LIMITS.archiveBytes)
    return stop(`The zip is larger than ${ZIP_LIMITS.archiveBytes / MB} MB.`);

  let zip: ZipFile;
  let entries: Entry[];
  try {
    zip = await openZip(data);
    entries = await readEntries(zip, ZIP_LIMITS.entries);
  } catch (error) {
    return stop(`This is not a readable zip file (${(error as Error).message}).`);
  }
  if (entries.length > ZIP_LIMITS.entries) return stop(`The zip has more than ${ZIP_LIMITS.entries} entries.`);
  if (entries.reduce((sum, e) => sum + e.uncompressedSize, 0) > ZIP_LIMITS.totalBytes)
    return stop(`The unpacked files are larger than ${ZIP_LIMITS.totalBytes / MB} MB in total.`);

  const seen = new Map<string, string>();
  for (const entry of entries) {
    const name = (entry.fileName as unknown as Buffer).toString('utf8');
    if (ignored(name)) continue;
    const add = (message: string): void => { issues.push({ path: name, message }); };

    const unsafe = unsafeName(name);
    if (unsafe) { add(unsafe); continue; }
    const type = (entry.externalFileAttributes >>> 16) & FILE_TYPE;
    if (type === 0o120000) { add('Symbolic links are not allowed.'); continue; }
    if (type !== 0 && type !== 0o100000 && type !== 0o040000) { add('Only normal files and folders are allowed.'); continue; }
    if (name.endsWith('/')) continue;

    // macOS cannot keep two files whose names differ only in case.
    const same = seen.get(name.toLowerCase());
    if (same !== undefined) {
      add(same === name ? 'This file is in the zip twice.' : `The name differs from "${same}" only in upper and lower case.`);
      continue;
    }
    seen.set(name.toLowerCase(), name);
    if (entry.generalPurposeBitFlag & 1) { add('Encrypted files are not supported.'); continue; }
    if (entry.uncompressedSize > ZIP_LIMITS.fileBytes) { add(`This file is larger than ${ZIP_LIMITS.fileBytes / MB} MB.`); continue; }
    try {
      const text = decode(await readContent(zip, entry));
      if (text === null || text.includes('\0')) {
        add('This is not a UTF-8 text file.');
        // Keep the name, so the file is not also reported as missing.
        files.set(name, '');
      } else {
        files.set(name, text);
      }
    } catch (error) {
      add(`This file is damaged (${(error as Error).message}).`);
      files.set(name, '');
    }
  }
  return { files: removeWrapper(files), issues };
}
