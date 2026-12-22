// Adds a problem to the repository: npm run add-problem -- <file.zip>
import { existsSync } from 'node:fs';
import { readFile } from 'node:fs/promises';
import { join } from 'node:path';
import { createInterface } from 'node:readline';
import { bundledDir, defaultDataDir } from '../paths.ts';
import { JobQueue } from '../runner/queue.ts';
import { findRunner, LANGUAGE_NAMES } from '../runner/languages.ts';
import { pythonFinder } from '../runner/python.ts';
import { detectToolchain } from '../runner/toolchain.ts';
import { formatIssues, loadBundled, writeBundled } from './bundled.ts';
import { parseProblem } from './format.ts';
import { verifyProblem } from './verify.ts';
import { readZip } from './zip.ts';

/** Only a clear yes counts. No input at all means no. */
function confirm(question: string): Promise<boolean> {
  return new Promise((resolve) => {
    const input = createInterface({ input: process.stdin, output: process.stdout });
    input.on('close', () => resolve(false));
    input.question(`${question} [y/N] `, (answer) => {
      resolve(/^y(es)?$/i.test(answer.trim()));
      input.close();
    });
  });
}

async function main(): Promise<number> {
  const args = process.argv.slice(2);
  if (args.length !== 1 || args[0]!.startsWith('-')) {
    console.error('Usage: npm run add-problem -- <file.zip>');
    return 2;
  }
  const { files, issues: zipIssues } = await readZip(await readFile(args[0]!));
  const { problem, issues } = files.size > 0 || zipIssues.length === 0 ? parseProblem(files) : { problem: null, issues: [] };
  const all = [...zipIssues, ...issues];
  if (!problem || all.length > 0) {
    console.log(`Invalid zip. No code was run.\n${formatIssues(all, '(zip)')}`);
    return 1;
  }

  const { id, title, stages, language } = problem.manifest;
  const root = bundledDir();
  const exists = existsSync(join(root, id));
  const old = exists ? (await loadBundled(root)).problems.get(id)?.manifest.language : undefined;
  if (old !== undefined && old !== language) {
    console.log(`${join(root, id)} is a ${LANGUAGE_NAMES[old]} problem. A problem cannot change its language, so give this ${LANGUAGE_NAMES[language]} problem another id. Nothing was changed.`);
    return 1;
  }
  if (exists && !await confirm(`${join(root, id)} already exists. Replace it with "${title}"?`)) {
    console.log('\nCancelled. Nothing was changed.');
    return 1;
  }
  const found = await findRunner(language, { toolchain: language === 'cpp' ? await detectToolchain() : { ok: false, message: '' }, python: pythonFinder() });
  if (!found.ok) {
    console.error(found.message);
    return 2;
  }
  console.log(`Verifying "${title}", ${stages.length} ${stages.length === 1 ? 'stage' : 'stages'} ...`);
  const result = await verifyProblem(problem, found.runner, new JobQueue());
  if (!result.ok) {
    const { stage, stageTitle, reason, output } = result.failure;
    console.log(`Verification failed in stage ${stage}, ${stageTitle}: ${reason}\nNothing was changed.\n\n${output}`);
    return 1;
  }
  const { notChecked } = result.verification;
  if (notChecked.length > 0) console.log(`Not fully checked, because of this computer's compiler: ${notChecked.join(', ')}.`);
  await writeBundled(root, id, files);
  console.log(`${exists ? 'Replaced' : 'Added'} ${join(root, id)}. Restart the app to see it.`);
  if (existsSync(join(defaultDataDir(), 'problems', id)))
    console.log(`Note: you also imported a problem with this id. The app keeps using that version, in ${join(defaultDataDir(), 'problems', id)}.`);
  return 0;
}

for (const signal of ['SIGINT', 'SIGTERM'] as const) process.on(signal, () => process.exit(130));
main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 2;
});
