import type { Checks, Language } from '../runner/types.ts';
import { findTests, moduleNameIssue } from './python-source.ts';
import type { Issue, ProblemFiles } from './zip.ts';

export interface Manifest {
  formatVersion: 1;
  /** Without this field, it is a C++ problem. */
  language: Language;
  id: string;
  title: string;
  category: string;
  /** Markdown introduction to the whole problem. */
  description?: string;
  difficulty: 'Easy' | 'Medium' | 'Hard';
  mode: 'single' | 'multi';
  checks: Checks;
  readOnly: string[];
  stages: { title: string }[];
}

export interface Stage {
  title: string;
  description: string;
  visibleTests: string;
  hiddenTests?: string;
  hints: string[];
  solution: Record<string, string>;
  bench?: string;
}

export interface Problem {
  manifest: Manifest;
  starter: Record<string, string>;
  support: Record<string, string>;
  stages: Stage[];
}

const HEADER = /\.(h|hh|hpp|hxx|inl|ipp|tpp)$/;
const CODE = /\.(h|hh|hpp|hxx|inl|ipp|tpp|cpp|cc|cxx)$/;
/** Also keeps a name from being read as a compiler option. */
const PART = /^[A-Za-z0-9_][A-Za-z0-9_.+-]*$/;
const CHECK_NAMES = ['asan', 'ubsan', 'tsan', 'benchmark'] as const;
const FIELDS = ['formatVersion', 'language', 'id', 'title', 'category', 'description', 'difficulty', 'mode', 'checks', 'readOnly', 'stages'];

const isObject = (value: unknown): value is Record<string, unknown> =>
  typeof value === 'object' && value !== null && !Array.isArray(value);
export const stageFolder = (index: number): string => String(index + 1).padStart(2, '0');

/** Blanks comments, strings and characters, and keeps every position the same. */
function withoutComments(code: string): string {
  return code.replace(/"(?:\\.|[^"\\\n])*"|(?<![\da-fA-F])'(?:\\.|[^'\\\n])'|\/\/[^\n]*|\/\*[\s\S]*?\*\//g,
    (m) => m.replace(/[^\n]/g, ' '));
}
export function testNames(code: string, language: Language): string[] {
  if (language === 'python') return findTests(code).map((t) => t.name);
  return [...withoutComments(code).matchAll(/\bTEST\s*\(\s*(\w+)\s*\)/g)].map((m) => m[1]!);
}

/**
 * Splits a test file into one piece per test. Code between tests, such as
 * includes and helpers, belongs to the test after it, so nothing gets lost.
 */
export function splitTests(code: string, language: Language): { name: string; code: string }[] {
  if (language === 'python') {
    let from = 0;
    return findTests(code).map(({ name, end }, i, all) => {
      const to = i < all.length - 1 ? end : code.length;
      const piece = { name, code: code.slice(from, to).replace(/^\s*\n/, '').trimEnd() };
      from = to;
      return piece;
    });
  }
  const plain = withoutComments(code);
  const starts = [...plain.matchAll(/\bTEST\s*\(\s*(\w+)\s*\)/g)];
  let from = 0;
  return starts.map((match, i) => {
    const next = starts[i + 1]?.index ?? code.length;
    let end = next;
    if (i < starts.length - 1) {
      let depth = 0;
      for (let k = match.index; k < next; k++) {
        if (plain[k] === '{') depth++;
        else if (plain[k] === '}' && --depth === 0) { end = k + 1; break; }
      }
    }
    const piece = { name: match[1]!, code: code.slice(from, end).replace(/^\s*\n/, '').trimEnd() };
    from = end;
    return piece;
  });
}

/** Checks problem.json. Returns the parts that could be read, even if others are wrong. */
function checkManifest(text: string, add: (message: string) => void): Partial<Manifest> {
  let json: unknown;
  try {
    json = JSON.parse(text.replace(/^\uFEFF/, ''));
  } catch (error) {
    add(`This is not valid JSON: ${(error as Error).message}`);
    return {};
  }
  if (!isObject(json)) {
    add('The file must contain one JSON object.');
    return {};
  }
  const data = json;
  const good: Partial<Manifest> = {};
  for (const key of Object.keys(data)) if (!FIELDS.includes(key)) add(`Unknown field "${key}".`);

  if (data.formatVersion !== 1) add('"formatVersion" must be the number 1.');
  if (data.language === undefined) good.language = 'cpp';
  else if (data.language === 'cpp' || data.language === 'python') good.language = data.language;
  else add('"language" must be "cpp" or "python". Without this field, it is a C++ problem.');
  if (typeof data.id === 'string' && data.id.length <= 64 && /^[a-z0-9]+(-[a-z0-9]+)*$/.test(data.id)) good.id = data.id;
  else add('"id" must be a slug of at most 64 characters: lowercase letters, digits and single hyphens, for example "lru-cache".');
  for (const [key, limit] of [['title', 100], ['category', 60]] as const) {
    const value = data[key];
    if (typeof value === 'string' && value.trim() && value.length <= limit && !/[\r\n]/.test(value)) good[key] = value.trim();
    else add(`"${key}" must be one line of text, 1 to ${limit} characters long.`);
  }
  if (data.description !== undefined) {
    const value = data.description;
    if (typeof value === 'string' && value.trim() && value.length <= 2000) good.description = value.trim();
    else add('"description" must be Markdown text, 1 to 2000 characters long. Leave the field out if there is no introduction.');
  }
  if (data.difficulty === 'Easy' || data.difficulty === 'Medium' || data.difficulty === 'Hard') good.difficulty = data.difficulty;
  else add('"difficulty" must be "Easy", "Medium" or "Hard".');
  if (data.mode === 'single' || data.mode === 'multi') good.mode = data.mode;
  else add('"mode" must be "single" or "multi".');

  const { checks, readOnly, stages } = data;
  if (!isObject(checks)) add('"checks" must be an object with "asan", "ubsan", "tsan" and "benchmark".');
  else {
    const wrong = CHECK_NAMES.filter((name) => typeof checks[name] !== 'boolean');
    for (const name of wrong) add(`"checks.${name}" must be true or false.`);
    for (const key of Object.keys(checks))
      if (!(CHECK_NAMES as readonly string[]).includes(key)) add(`Unknown field "checks.${key}".`);
    if (good.language === 'python')
      for (const name of CHECK_NAMES)
        if (checks[name] === true) add(`"checks.${name}" must be false, because Python problems have no sanitizers and no benchmark.`);
    if (wrong.length === 0) good.checks = {
      asan: checks.asan === true, ubsan: checks.ubsan === true, tsan: checks.tsan === true, benchmark: checks.benchmark === true,
    };
  }
  if (Array.isArray(readOnly) && readOnly.every((p) => typeof p === 'string')) good.readOnly = readOnly;
  else add('"readOnly" must be a list of paths inside starter/. Use [] if there are none.');
  if (!Array.isArray(stages) || stages.length === 0 || stages.length > 99) add('"stages" must be a list of 1 to 99 stages.');
  else {
    stages.forEach((stage: unknown, i) => {
      const ok = isObject(stage) && typeof stage.title === 'string' && stage.title.trim() &&
        stage.title.length <= 100 && !/[\r\n]/.test(stage.title);
      if (!ok) add(`"stages[${i}].title" must be one line of text, 1 to 100 characters long.`);
      if (isObject(stage))
        for (const key of Object.keys(stage)) if (key !== 'title') add(`Unknown field "stages[${i}].${key}".`);
    });
    good.stages = stages.map((s: unknown) => ({ title: isObject(s) ? String(s.title).trim() : '' }));
  }
  return good;
}

/** Checks a whole problem and reports everything that is wrong with it. */
export function parseProblem(files: ProblemFiles): { problem: Problem | null; issues: Issue[] } {
  const issues: Issue[] = [];
  const add = (path: string, message: string): void => { issues.push({ path, message }); };
  /** Files under a folder, with that folder removed from their paths. */
  const under = (folder: string): Record<string, string> => Object.fromEntries(
    [...files].filter(([p]) => p.startsWith(folder)).map(([p, text]) => [p.slice(folder.length), text]));

  const json = files.get('problem.json');
  let manifest: Partial<Manifest> = {};
  if (json !== undefined) manifest = checkManifest(json, (m) => add('problem.json', m));
  else {
    const deeper = [...files.keys()].find((p) => p.endsWith('/problem.json'));
    add('problem.json', deeper
      ? `This file is missing at the top of the zip. There is one at "${deeper}", but only one wrapping folder is allowed.`
      : 'This file is missing.');
  }

  // Without a readable language, the test files tell it, so that the other messages make sense.
  const language = manifest.language ?? ([...files.keys()].some((p) => p.endsWith('/tests/visible.py')) ? 'python' : 'cpp');
  const python = language === 'python';
  const extension = python ? 'py' : 'cpp';
  /** Why a file belongs to a problem in the other language, or ''. */
  const otherLanguage = (path: string): string => {
    if (python && CODE.test(path)) return 'A Python problem cannot contain C++ files.';
    if (!python && path.endsWith('.py'))
      return manifest.language === 'cpp' ? 'A C++ problem cannot contain Python files. For a Python problem, add "language": "python" to problem.json.' : 'A C++ problem cannot contain Python files.';
    return '';
  };

  const known = new Set(['problem.json']);
  const checkName = (path: string, name: string): boolean => {
    if (python) {
      const issue = otherLanguage(name) || (!name.endsWith('.py') ? 'Only Python files are allowed here (.py).'
        : name.slice(0, -'.py'.length).split('/').map(moduleNameIssue).find(Boolean));
      if (issue) add(path, issue);
      return !issue;
    }
    if (!name.split('/').every((part) => PART.test(part))) {
      add(path, 'Use only letters, digits and _ . + - in names, and start them with a letter, digit or _.');
      return false;
    }
    if (/^(include\/)?((test|bench)\.h$|qdp\/)/.test(name)) {
      add(path, 'This name is reserved for the headers of QuantDevPrep.');
      return false;
    }
    return true;
  };

  const starter = under('starter/');
  const support = under('support/');
  const starterNames = Object.keys(starter);
  if (starterNames.length === 0) add('starter/', 'This folder is missing or empty. It holds the files the user starts with.');
  for (const name of starterNames) {
    const path = `starter/${name}`;
    known.add(path);
    if (!checkName(path, name)) continue;
    if (/^(support|tests)\/|^bench\.cpp$/.test(name)) add(path, python ? 'support/ and tests/ are reserved in the project. Use another name.' : 'support/, tests/ and bench.cpp are reserved in the project. Use another name.');
    else if (!python && !CODE.test(name)) add(path, otherLanguage(name) || 'Only C++ files are allowed here (.h .hh .hpp .hxx .inl .ipp .tpp .cpp .cc .cxx).');
  }
  for (const name of Object.keys(support)) {
    const path = `support/${name}`;
    known.add(path);
    if (!checkName(path, name)) continue;
    if (python) {
      // Both folders are searched for imports, so only one of the two would ever be found.
      const module = (file: string): string => file.replace(/\.py$|\/.*/, '');
      const twin = starterNames.find((s) => module(s) === module(name));
      if (twin !== undefined) add(path, `The name "${module(name)}" is also used by starter/${twin}. Tests could import only one of them, so use another name.`);
    } else if (!HEADER.test(name)) add(path, otherLanguage(name) || 'Only header files are allowed here, because support files are not compiled on their own.');
  }

  const readOnly = manifest.readOnly ?? [];
  readOnly.forEach((name, i) => {
    if (readOnly.indexOf(name) !== i) add('problem.json', `"readOnly" lists "${name}" twice.`);
    else if (!Object.hasOwn(starter, name)) add('problem.json', `"readOnly" lists "${name}", but starter/${name} does not exist.`);
  });
  const editable = starterNames.filter((name) => !readOnly.includes(name));
  if (starterNames.length > 0 && editable.length === 0) add('problem.json', 'Every starter file is read-only, so there is nothing to edit.');
  if (manifest.mode === 'single' && starterNames.length > 1)
    add('starter/', `A problem with "mode": "single" has exactly one starter file, but there are ${starterNames.length}. Use "multi", or move ${python ? 'helpers' : 'helper headers'} to support/.`);

  const stages = (manifest.stages ?? []).map(({ title }, i): Stage => {
    const folder = `stages/${stageFolder(i)}/`;
    const own = under(folder);
    const required = (name: string): string => {
      const text = own[name];
      known.add(folder + name);
      if (text === undefined) add(folder + name, 'This file is missing.');
      else if (!text.trim()) add(folder + name, 'This file is empty.');
      return text ?? '';
    };
    const optional = (name: string): string | undefined => (own[name] === undefined ? undefined : required(name));

    const description = required('description.md');
    const visibleTests = required(`tests/visible.${extension}`);
    const hiddenTests = optional(`tests/hidden.${extension}`);
    const names = new Map<string, string>();
    for (const [name, code] of [[`tests/visible.${extension}`, visibleTests], [`tests/hidden.${extension}`, hiddenTests]] as const) {
      if (!code?.trim()) continue;
      const found = testNames(code, language);
      if (found.length === 0) add(folder + name, python ? 'There is no test in this file. A test is a function at the top level whose name starts with test_.' : 'There is no TEST(name) in this file.');
      for (const test of found) {
        if (names.has(test)) add(folder + name, `The test name "${test}" is already used in ${names.get(test)}. Names must be unique in a stage.`);
        names.set(test, name);
      }
      for (const test of python ? findTests(code) : []) {
        if (test.hasParameters) add(folder + name, `The test "${test.name}" has parameters. A test is called without arguments, so it cannot have any.`);
        if (test.isAsync) add(folder + name, `The test "${test.name}" is async. A test must be a normal function.`);
      }
    }

    const bench = python ? undefined : optional('bench.cpp');
    if (bench?.trim()) {
      const count = [...withoutComments(bench).matchAll(/\bBENCH\s*\(/g)].length;
      if (count !== 1) add(`${folder}bench.cpp`, `This file must contain exactly one BENCH("..."), but it has ${count}.`);
    }
    if (bench !== undefined && manifest.checks?.benchmark === false)
      add(`${folder}bench.cpp`, 'There is a benchmark, but "checks.benchmark" is false. Set it to true or remove this file.');

    const hints: string[] = [];
    const numbers = Object.keys(own).map((n) => /^hints\/([1-9]\d*)\.md$/.exec(n)?.[1]).filter((n) => n !== undefined)
      .map(Number).sort((a, b) => a - b);
    numbers.forEach((n, k) => {
      hints.push(required(`hints/${n}.md`));
      if (n !== k + 1 && numbers[k - 1] !== n - 1) add(`${folder}hints/${n}.md`, `Hints are numbered 1.md, 2.md and so on, but ${n - 1}.md is missing.`);
    });

    const solution: Record<string, string> = {};
    for (const name of editable) {
      const path = `solution/${name}`;
      known.add(folder + path);
      if (own[path] === undefined) add(folder + path, 'This file is missing. A solution contains every editable starter file, also the unchanged ones.');
      else solution[name] = own[path];
    }
    for (const name of Object.keys(own).filter((n) => n.startsWith('solution/')).map((n) => n.slice('solution/'.length))) {
      if (editable.includes(name)) continue;
      known.add(`${folder}solution/${name}`);
      add(`${folder}solution/${name}`, readOnly.includes(name)
        ? 'This file is read-only, so a solution must not contain it.'
        : 'This file is not in starter/. Users cannot add files, so a solution cannot either.');
    }
    return {
      title, description, visibleTests, hints, solution,
      ...(hiddenTests === undefined ? {} : { hiddenTests }), ...(bench === undefined ? {} : { bench }),
    };
  });
  if (!python && manifest.checks?.benchmark && stages.length > 0 && !stages.some((s) => s.bench !== undefined))
    add('problem.json', '"checks.benchmark" is true, but no stage has a bench.cpp.');

  // Without a stage list, every stage file would look unexpected.
  const extraStages = new Set<string>();
  for (const path of files.keys()) {
    if (known.has(path) || (path.startsWith('stages/') && !manifest.stages)) continue;
    const folder = /^stages\/([^/]+)\//.exec(path)?.[1];
    if (folder !== undefined && !stages.some((_, i) => stageFolder(i) === folder)) extraStages.add(folder);
    else if (python && /^stages\/[^/]+\/bench\./.test(path)) add(path, 'Python problems have no benchmark. Remove this file.');
    else if (otherLanguage(path)) add(path, otherLanguage(path));
    else add(path, 'Unexpected file. Check its name and folder, or remove it.');
  }
  for (const folder of extraStages)
    add(`stages/${folder}/`, `This folder does not match a stage in problem.json. It lists ${stages.length} ${stages.length === 1 ? 'stage' : 'stages'}, so the folders are 01${stages.length > 1 ? ` to ${stageFolder(stages.length - 1)}` : ''}.`);

  if (issues.length > 0) return { problem: null, issues };
  return { problem: { manifest: { ...(manifest as Manifest), formatVersion: 1, language }, starter, support, stages }, issues };
}
