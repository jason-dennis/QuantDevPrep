import { mkdir, writeFile } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import type { LoadedDrills } from '../../server/drills/load.ts';
import { parseProbability, parseQuiz, parseStructures, type Parsed } from '../../server/drills/format.ts';

export const quizFile = {
  formatVersion: 1, id: 'dummy', title: 'Dummy Section',
  questions: [
    { id: 'dummy-01', type: 'choice', question: 'Which one is a fruit?', options: ['Apple', 'Stone', 'Chair', 'Cloud'], answer: 0, explanation: 'It grows on a tree.' },
    { id: 'dummy-02', type: 'number', question: 'How much is 1/4 in percent?', answer: 25, tolerance: 0.1, explanation: 'A quarter of 100.' },
    { id: 'dummy-03', type: 'text', question: 'What does this print?\n\n```\nprint([1, 2])\n```', answer: '[1, 2]', explanation: 'A list.' },
    { id: 'dummy-04', type: 'open', question: 'Why test?', points: ['Finds bugs', 'Allows changes', 'Shows how it is used'], explanation: 'It saves time.' },
  ],
};
export const structuresFile = {
  formatVersion: 1,
  scenarios: [{
    id: 's-dummy', title: 'Dummy Phone Book', difficulty: 'Easy', story: 'Find a number by its name.', operations: ['Find: 10 per second'],
    answer: 'A secret hash table.', points: ['Secret point one', 'Secret point two', 'Secret point three'], trap: 'A secret trap.',
    change: { story: 'Now a secret change comes.', answer: 'A secret tree.', points: ['Late point one', 'Late point two'] },
  }],
};
export const probabilityFile = {
  formatVersion: 1,
  problems: [
    { id: 'p-dummy-coin', topic: 'Dummy Topic', difficulty: 'Easy', title: 'Three Coins', question: 'What is the chance of exactly one head?', hint: 'Count the secret cases.', answer: '3/8', tolerance: 0.0006, explanation: 'There are 8 secret cases.' },
    { id: 'p-dummy-die', topic: 'Other Topic', difficulty: 'Hard', title: 'One Die', question: 'What is the largest number?', hint: 'Look at a secret die.', answer: '6', tolerance: 0, explanation: 'It has secret sides.' },
  ],
};

const value = <T>({ value: found, issues }: Parsed<T>): T => {
  if (!found) throw new Error(JSON.stringify(issues));
  return found;
};
export const dummyDrills = (): LoadedDrills => ({
  sections: [value(parseQuiz('quiz', JSON.stringify(quizFile)))],
  scenarios: value(parseStructures('structures', JSON.stringify(structuresFile))),
  problems: value(parseProbability('probability', JSON.stringify(probabilityFile))), broken: [],
});

export async function writeDrills(root: string, change: Record<string, string> = {}): Promise<void> {
  const files = { 'quiz/dummy.json': JSON.stringify(quizFile), 'structures.json': JSON.stringify(structuresFile), 'probability.json': JSON.stringify(probabilityFile), ...change };
  for (const [name, text] of Object.entries(files)) {
    await mkdir(dirname(join(root, name)), { recursive: true });
    await writeFile(join(root, name), text);
  }
}
