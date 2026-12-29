import { parseChallenge, type Challenge } from '../../server/challenges/format.ts';

/** Two minimal challenges for tests, without NumPy. The result of a day is what play() returns. They are never bundled. */
export function challengeSettings(language: 'cpp' | 'python' = 'cpp') {
  return {
    formatVersion: 1,
    id: language === 'cpp' ? 'dummy-game' : 'py-dummy-game',
    title: language === 'cpp' ? 'Dummy Game' : 'Python Dummy Game',
    language,
    difficulty: 'Easy',
    summary: 'Return a large number.',
    timeLimitSeconds: 3,
    // play() gets the last two digits, so a test can choose the day on which something happens.
    sets: {
      practice: { seeds: [1, 2, 3], baseline: 10, reference: 20 },
      score: { seeds: [7700001, 7700002, 7700003, 7700004], baseline: 10, reference: 20 },
      final: { seeds: [8800001, 8800002, 8800003, 8800004], baseline: 10, reference: 20 },
    },
  };
}

export const cppStrategy = (body: string): string => `#pragma once
#include "market.h"

class Strategy {
public:
    double play(int day) {
        (void)day;
        ${body}
    }
};
`;
export const pythonStrategy = (body: string): string => `class Strategy:\n    def play(self, day):\n        ${body}\n`;

const CPP_DAY = `#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

qdp::DayResult run_day(std::uint64_t seed) {
    const int day = static_cast<int>(seed % 100);
    Strategy strategy;
    const double value = strategy.play(day);
    if (value > kLargest) throw std::runtime_error("play: the value is too large");
    return {value, {{"Value", value}, {"Secret detail", day * 1.5}}, {0, value, -5}};
}
`;
const PYTHON_DAY = `LARGEST = 1000


def run_day(make_strategy, seed):
    value = make_strategy().play(seed % 100)
    if value > LARGEST:
        raise ValueError("play: the value is too large")
    return {"result": value, "details": {"Value": value, "Secret detail": seed % 100 * 1.5}, "chart": [0, value, -5]}
`;

export function challengeFiles(language: 'cpp' | 'python' = 'cpp'): Record<string, string> {
  const cpp = language === 'cpp';
  const name = cpp ? 'strategy.h' : 'strategy.py';
  const code = (value: number, note: string): string =>
    (cpp ? cppStrategy(`return ${value};  // ${note}`) : pythonStrategy(`return ${value}  # ${note}`));
  return {
    'challenge.json': JSON.stringify(challengeSettings(language), null, 2),
    'description.md': '# The game\n\nReturn a number from `play`.\n',
    'hints/1.md': 'A larger number is better.',
    'hints/2.md': 'Try 30.',
    ...(cpp ? { 'market/market.h': '#pragma once\ninline constexpr double kLargest = 1000;\n', 'market/run_day.cpp': CPP_DAY } : { 'market/market.py': PYTHON_DAY }),
    [`starter/${name}`]: code(0, 'TODO'),
    [`baseline/${name}`]: code(10, 'the simple secret'),
    [`solution/${name}`]: code(20, 'the reference secret'),
  };
}

export function dummyChallenge(language: 'cpp' | 'python' = 'cpp', settings: object = {}): Challenge {
  const files = { ...challengeFiles(language), 'challenge.json': JSON.stringify({ ...challengeSettings(language), ...settings }) };
  const { challenge, issues } = parseChallenge(new Map(Object.entries(files)));
  if (!challenge) throw new Error(JSON.stringify(issues));
  return challenge;
}
