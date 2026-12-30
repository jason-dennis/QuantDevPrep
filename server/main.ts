import { existsSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildApp } from './app.ts';
import { loadChallenges } from './challenges/load.ts';
import { openDatabase } from './db.ts';
import { loadDrills } from './drills/load.ts';
import { Interviews } from './interviews/interviews.ts';
import { loadInterviews } from './interviews/load.ts';
import { bundledDir, challengesDir, defaultDataDir, drillsDir, interviewsDir } from './paths.ts';
import { formatIssues, loadBundled } from './problems/bundled.ts';
import { ProblemStore } from './problems/store.ts';
import { pythonFinder } from './runner/python.ts';
import { detectToolchain } from './runner/toolchain.ts';

async function main(): Promise<void> {
  const port = Number(process.env.QDP_PORT ?? 4747);
  if (!Number.isInteger(port) || port < 1 || port > 65535) throw new Error('QDP_PORT must be a port number.');
  if (!existsSync(fileURLToPath(new URL('../dist/index.html', import.meta.url))))
    throw new Error('The web app is not built yet. Run: npm install');

  const dataDir = defaultDataDir();
  const db = openDatabase(dataDir);
  const { problems, skipped } = await loadBundled(bundledDir());
  const challenges = await loadChallenges(challengesDir());
  const planned = await loadInterviews(interviewsDir(), new Set([...problems.keys(), ...skipped.map((s) => s.folder)]));
  const interviews = new Interviews(db, planned);
  const drills = await loadDrills(drillsDir());
  const published = new Map([...problems, ...planned.interviews.map(({ problem }) => [problem.manifest.id, problem] as const)]);
  const store = new ProblemStore(dataDir, db, published, (id) => interviews.access(id));
  await store.open();
  const toolchain = detectToolchain();
  const python = pythonFinder();
  const app = buildApp({ db, store, challenges, interviews, drills, toolchain, python, port });

  let closing = false;
  for (const signal of ['SIGINT', 'SIGTERM'] as const) {
    process.on(signal, () => {
      if (closing) process.exit(1);
      closing = true;
      // process.exit also ends compilers and tests that are still running.
      void app.close().finally(() => { db.close(); process.exit(0); });
    });
  }
  try {
    // Only this computer can connect.
    await app.listen({ port, host: '127.0.0.1' });
  } catch (error) {
    if ((error as NodeJS.ErrnoException).code !== 'EADDRINUSE') throw error;
    throw new Error(`Port ${port} is already in use. Is QuantDevPrep already running? To use another port: QDP_PORT=4748 npm start`);
  }
  console.log(`QuantDevPrep is running at http://localhost:${port}\nData folder: ${dataDir}\nBundled problems: ${problems.size}\nTrading challenges: ${challenges.challenges.size}\nInterviews: ${planned.interviews.length}\nDrills: ${drills.sections.reduce((n, s) => n + s.questions.length, 0)} quiz questions, ${drills.scenarios.length} scenarios, ${drills.problems.length} probability problems`);
  for (const { folder, issues } of [
    ...skipped.map((s) => ({ ...s, folder: join(bundledDir(), s.folder) })),
    ...challenges.skipped.map((s) => ({ ...s, folder: join(challengesDir(), s.folder) })),
  ])
    console.log(`\nSkipped ${folder}, because it is not valid:\n${formatIssues(issues, '(folder)')}\n`);

  for (const { file, issues } of drills.broken) console.log(`\nSkipped ${join(drillsDir(), file)}, because it is not valid:\n${formatIssues(issues, '(file)')}\n`);
  // Without names, because interviews are secret.
  for (const error of planned.errors) console.log(error);

  const found = await toolchain;
  if (!found.ok) console.log(`\n${found.message}\nThe app works without it, but cannot import C++ problems or run C++ code.`);
  else {
    const { version, sanitizers } = found.toolchain;
    const missing = Object.entries(sanitizers).filter(([, ok]) => !ok).map(([name]) => ({ asan: 'ASan', ubsan: 'UBSan', tsan: 'TSan' })[name]);
    console.log(`Compiler: ${version}${missing.length > 0 ? `\nNot available with this compiler: ${missing.join(', ')}` : ''}`);
  }
  const foundPython = await python();
  console.log(foundPython.ok ? `${foundPython.python.version}, ${foundPython.python.packages}` : `\n${foundPython.message}\nThe C++ problems work without it.`);
}

main().catch((error: unknown) => {
  console.error(error instanceof Error ? error.message : error);
  process.exit(1);
});
