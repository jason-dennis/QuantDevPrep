// The Python for tests: QDP_PYTHON, or any Python from 3.11 on. Without QDP_PYTHON, tests that need NumPy and pandas are skipped.
import { detectPython, findBasePython, type Python } from '../server/runner/python.ts';

const complete = process.env.QDP_PYTHON ? await detectPython() : null;
// A wrong setting must not look like skipped tests.
if (complete && !complete.ok) throw new Error(complete.message);
const base = complete ?? await findBasePython();
if (!base.ok) console.warn(`Python tests are skipped. ${base.message}`);
else if (!complete) console.warn('Tests with NumPy and pandas are skipped, because QDP_PYTHON is not set.');

export const python: Python | null = base.ok ? base.python : null;
export const hasPackages = complete !== null;
export const findPython = () => Promise.resolve(python ? { ok: true as const, python } : { ok: false as const, message: 'No Python' });
