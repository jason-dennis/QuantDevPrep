// Builds one strategy together with its market, and runs it on simulated days.
import { mkdir, writeFile } from 'node:fs/promises';
import { constants } from 'node:os';
import { join } from 'node:path';
import { buildCpp, HEADERS, type CppBuild } from '../runner/build.ts';
import { readResults, signalName, withoutFolders } from '../runner/job.ts';
import type { Environments } from '../runner/languages.ts';
import { runProcess, type ProcessResult } from '../runner/process.ts';
import { checkSyntax, PYTHON_OPTIONS, PYTHON_PROGRAMS, type Python } from '../runner/python.ts';
import { makeTempFolder, removeTempFolder } from '../runner/temp.ts';
import type { Toolchain } from '../runner/toolchain.ts';
import { DEFAULT_LIMITS, type CompileResult, type Language, type Limits } from '../runner/types.ts';
import { STRATEGY_FILE, type Challenge } from './format.ts';

export type Tools =
  | { language: 'cpp'; version: string; toolchain: Toolchain }
  | { language: 'python'; version: string; python: Python };

/** Only looks for what this language needs. */
export async function findTools(language: Language, { toolchain, python }: Environments): Promise<{ ok: true; tools: Tools } | { ok: false; message: string }> {
  if (language === 'python') {
    const found = await python();
    return found.ok ? { ok: true, tools: { language, version: `${found.python.version}, ${found.python.packages}`, python: found.python } } : found;
  }
  const found = await toolchain;
  return found.ok ? { ok: true, tools: { language, version: found.toolchain.version, toolchain: found.toolchain } } : found;
}

export interface Day {
  /** null if it is not a finite number. */
  result: number | null;
  ms: number | null;
  details: [name: string, value: number | null][];
  chart: (number | null)[];
}

export interface DaysResult {
  /** The days that were finished, also after an error. */
  days: Day[];
  total: number;
  /** The average over all days, or null if a day is missing or wrong. */
  average: number | null;
  /** Why there is no average, or ''. It names the day, but never its seed. */
  error: string;
  /** What the strategy printed. */
  output: string;
  /** The time of the whole program. This is what the limit is about. */
  ms: number;
}

const MAX_ERROR = 2000;
const cut = (text: string): string => (text.length > MAX_ERROR ? `${text.slice(0, MAX_ERROR)}...` : text);

const toDay = (line: Record<string, unknown>): Day => ({
  result: line.result as number | null, ms: line.ms as number | null,
  details: Object.entries(line.details as Record<string, number | null>), chart: line.chart as (number | null)[],
});

/** Why a run has no result, or ''. */
function whyNot(run: ProcessResult, days: Day[], message: string | undefined, total: number, seconds: number): string {
  // A result that is not a number does not stop the program, so it can come before another error.
  const wrong = days.findIndex((d) => typeof d.result !== 'number');
  if (wrong !== -1) return `The result of day ${wrong + 1} of ${total} is not a finite number`;
  const at = `on day ${days.length + 1} of ${total}`;
  const where = days.length < total ? at : 'after the last day';
  if (message !== undefined) return `O${at.slice(1)}: ${message}`;
  if (run.timedOut) return `Stopped after ${seconds} s, ${where}`;
  if (run.signal) return `Crashed with ${signalName(constants.signals[run.signal])}, ${where}`;
  if (days.length < total || run.code !== 0) return `The program ended early with code ${run.code}, ${where}`;
  return '';
}

/** A strategy and its market in a temporary folder. */
export class Project {
  /** Contains the market and the strategy next to each other. */
  readonly root: string;
  readonly cwd: string;
  private program = '';
  private runs = 0;

  private constructor(readonly tools: Tools, readonly limits: Limits, readonly temp: string) {
    this.root = join(temp, 'project');
    this.cwd = join(temp, 'cwd');
  }

  /** Calls `use` with a new project, which is always removed afterwards. */
  static async with<T>(
    { market, language }: Pick<Challenge, 'market' | 'language'>, strategy: string, tools: Tools, limits: Partial<Limits>, use: (project: Project) => Promise<T>,
  ): Promise<T> {
    const temp = makeTempFolder('job');
    try {
      const project = new Project(tools, { ...DEFAULT_LIMITS, ...limits }, temp);
      await mkdir(project.root);
      // Strategies start in an empty folder, away from the sources.
      await mkdir(project.cwd);
      for (const [name, text] of Object.entries({ ...market, [STRATEGY_FILE[language]]: strategy })) await writeFile(join(project.root, name), text);
      return await use(project);
    } finally {
      await removeTempFolder(temp);
    }
  }

  readonly clean = (text: string): string => withoutFolders(text, [this.root, this.temp, HEADERS, PYTHON_PROGRAMS]);

  buildCpp(toolchain: Toolchain, name: string, flags: string[]): Promise<CppBuild> {
    return buildCpp(toolchain, {
      name, flags, shownFlags: flags, sources: ['run_day.cpp', join(HEADERS, 'score_main.cpp')], include: ['-I.'],
      cwd: this.root, temp: this.temp, timeoutMs: this.limits.compileMs, clean: this.clean,
    });
  }

  /** Compiles C++, or looks for syntax errors in Python. */
  async compile(): Promise<CompileResult> {
    if (this.tools.language === 'python') {
      const { root, cwd, temp, clean, limits } = this;
      return checkSyntax(this.tools.python, { root, cwd, temp, clean, timeoutMs: limits.compileMs, outputBytes: limits.outputBytes });
    }
    const { program, ...result } = await this.buildCpp(this.tools.toolchain, 'score', ['-O2', '-Wall', '-Wextra']);
    this.program = program;
    return result;
  }

  /** Runs all days in one process. Needs compile() first. */
  async run(seeds: number[], seconds: number): Promise<DaysResult> {
    const path = join(this.temp, `days-${this.runs++}.jsonl`);
    const [program, ...args] = this.tools.language === 'python'
      ? [this.tools.python.command, ...PYTHON_OPTIONS, join(PYTHON_PROGRAMS, 'run_score.py'), this.root] : [this.program];
    const run = await runProcess(program!, [...args, path, ...seeds.map(String)], { cwd: this.cwd, timeoutMs: seconds * 1000, outputBytes: this.limits.outputBytes });
    if (run.startError) throw new Error(`The strategy could not be started: ${run.startError}`);
    const lines = await readResults(path) as Record<string, unknown>[];
    const days = lines.filter((line, i) => line.error === undefined && line.seed === seeds[i]).map(toDay);
    const message = lines.find((line) => line.error !== undefined)?.error;
    const error = whyNot(run, days, message === undefined ? undefined : cut(this.clean(String(message))), seeds.length, seconds);
    return {
      days, total: seeds.length, error, ms: run.ms,
      average: error ? null : days.reduce((sum, d) => sum + d.result!, 0) / days.length,
      output: this.clean([run.stdout, run.stderr].filter((text) => text.trim()).join('\n').trimEnd()),
    };
  }
}
