// Imports a problem zip from the command line, with the same steps as the app:
//   npm run import -- <file.zip> [--replace] [--publish]
//   npm run import -- --list
import { readFile } from 'node:fs/promises';
import { openDatabase } from '../db.ts';
import { bundledDir, defaultDataDir } from '../paths.ts';
import { LANGUAGE_NAMES } from '../runner/languages.ts';
import { JobQueue } from '../runner/queue.ts';
import { pythonFinder } from '../runner/python.ts';
import { detectToolchain } from '../runner/toolchain.ts';
import { loadBundled } from './bundled.ts';
import { ImportJob } from './import.ts';
import { ProblemStore } from './store.ts';

async function main(): Promise<number> {
  const args = process.argv.slice(2);
  const file = args.find((a) => !a.startsWith('--'));
  const list = args.includes('--list');
  if (!file && !list) {
    console.error('Usage: npm run import -- <file.zip> [--replace] [--publish]\n       npm run import -- --list');
    return 2;
  }
  const zip = file ? await readFile(file) : null;
  const dataDir = defaultDataDir();
  console.log(`Data folder: ${dataDir}`);
  const db = openDatabase(dataDir);
  const store = new ProblemStore(dataDir, db, (await loadBundled(bundledDir())).problems);
  await store.open();

  if (!zip) {
    for (const place of ['problems', 'drafts'] as const) {
      const { problems, errors } = await store.list(place);
      console.log(`${place === 'problems' ? 'Published' : 'Drafts'}: ${problems.length}`);
      for (const { manifest: m } of problems) console.log(`  ${m.id}: ${m.title} (${LANGUAGE_NAMES[m.language]}, ${m.category}, ${m.difficulty}, ${m.stages.length} stages)`);
      for (const error of errors) console.log(`  ${error}`);
    }
    return 0;
  }

  const job = new ImportJob({ store, queue: new JobQueue(), toolchain: detectToolchain(), python: pythonFinder() });
  job.subscribe((state) => {
    if (state.step !== 'verifying' || !state.progress) return;
    const { stage, stages, event } = state.progress;
    if (event.state !== 'active') console.log(`  stage ${stage} of ${stages}: ${event.step} ${event.state}${event.note ? ` (${event.note})` : ''}`);
  });
  let state = await job.start(zip);
  if (state.step === 'exists') {
    const where = [state.published !== null && (state.bundled ? 'bundled' : 'published'), state.draft !== null && 'a draft'].filter(Boolean).join(' and ');
    console.log(`The id "${state.id}" already exists (${where}).`);
    if (!args.includes('--replace')) {
      await job.decide('cancel');
      console.log('Cancelled. Nothing was changed. Use --replace to replace it.');
      return 1;
    }
    state = await job.decide('replace');
  }
  switch (state.step) {
    case 'invalid':
      console.log(`Invalid zip, ${state.issues.length} ${state.issues.length === 1 ? 'problem' : 'problems'}. No code was run.`);
      for (const { path, message } of state.issues) console.log(`  ${path || '(zip)'}: ${message}`);
      return 1;
    case 'failed':
      console.log(`Verification failed in stage ${state.failure.stage}, ${state.failure.stageTitle}: ${state.failure.reason}\n\n${state.failure.output}`);
      return 1;
    case 'ready':
      if (state.notChecked.length > 0) console.log(`Not fully checked, because of this computer's compiler: ${state.notChecked.join(', ')}.`);
      if (!args.includes('--publish')) console.log(`"${state.title}" is saved as a draft.`);
      else {
        await store.publish(state.id);
        console.log(`"${state.title}" is published.`);
      }
      return 0;
    default:
      console.error(state.step === 'error' ? state.message : `Unexpected state: ${state.step}`);
      return 2;
  }
}

for (const signal of ['SIGINT', 'SIGTERM'] as const) process.on(signal, () => process.exit(130));
main().then((code) => { process.exitCode = code; }, (error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exitCode = 2;
});
