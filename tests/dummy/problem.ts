/** A minimal problem for tests and manual checks. The app never contains it. */
export function dummyManifest() {
  return {
    formatVersion: 1,
    id: 'dummy-add',
    title: 'Dummy Add',
    category: 'Test Only',
    description: 'Build a tiny library that adds numbers. All numbers have the type `Number`.',
    difficulty: 'Easy',
    mode: 'multi',
    checks: { asan: true, ubsan: true, tsan: true, benchmark: true },
    readOnly: ['include/types.h'],
    stages: [{ title: 'Add two numbers' }, { title: 'Add a list of numbers' }],
  };
}

const header = (stage: 0 | 1 | 2): string => `#pragma once
#include <vector>
#include "types.h"

Number add(Number a, Number b);
${stage === 2 ? 'Number add_all(const std::vector<Number>& numbers);\n' : ''}`;

const addition = '#include "add.h"\n\nNumber add(Number a, Number b) {\n    return a + b;\n}\n';

export function dummyFiles(): Record<string, string> {
  return {
    'problem.json': JSON.stringify(dummyManifest(), null, 2),
    'starter/include/types.h': '#pragma once\n\nusing Number = long long;\n',
    'starter/include/add.h': header(0),
    'starter/src/add.cpp': '#include "add.h"\n\nNumber add(Number a, Number b) {\n    // TODO\n    return 0;\n}\n',
    'support/tables.h': `#pragma once
#include "add.h"
#include "test.h"

#define CHECK_SUM(a, b, sum)                                              \\
    qdp::check_table(QDP_HERE(add(a, b)), {"a", "b", "sum"},              \\
                     {{#a, #b, qdp::to_text(add(a, b))}}, {{#a, #b, #sum}})
`,
    'stages/01/description.md': 'Write a function that adds two numbers.\n\n- `add(a, b)` returns the sum.\n- Negative numbers are allowed.\n\n```\nadd(2, 3) -> 5\n```\n',
    'stages/01/tests/visible.cpp': '#include "tables.h"\n\nTEST(adds_small_numbers) {\n    CHECK_EQ(add(2, 3), 5);\n}\n\nTEST(adds_zero) {\n    CHECK_SUM(7, 0, 7);\n}\n',
    'stages/01/tests/hidden.cpp': '#include "tables.h"\n\nTEST(adds_negative_numbers) {\n    CHECK_SUM(-2, -3, -5);\n}\n',
    'stages/01/hints/1.md': 'C++ has an operator for this.',
    'stages/01/hints/2.md': 'It is `+`.',
    'stages/01/solution/include/add.h': header(1),
    'stages/01/solution/src/add.cpp': addition,
    'stages/02/description.md': 'Now add a whole list.\n\n- `add_all(numbers)` returns the sum of all numbers, or `0` for an empty list.\n',
    'stages/02/tests/visible.cpp': '#include "add.h"\n#include "test.h"\n\nTEST(adds_a_list) {\n    CHECK_EQ(add_all({1, 2, 3}), 6);\n}\n',
    'stages/02/tests/hidden.cpp': '#include "add.h"\n#include "test.h"\n\nTEST(empty_list_is_zero) {\n    CHECK_EQ(add_all({}), 0);\n}\n',
    'stages/02/solution/include/add.h': header(2),
    'stages/02/solution/src/add.cpp': `${addition}\nNumber add_all(const std::vector<Number>& numbers) {\n    Number sum = 0;\n    for (const Number n : numbers) sum = add(sum, n);\n    return sum;\n}\n`,
    'stages/02/bench.cpp': '#include "add.h"\n#include "bench.h"\n\nBENCH("100,000 lists of 100 numbers") {\n    const std::vector<Number> numbers(100, 7);\n    bench.run(100\'000, [&](std::size_t) { qdp::keep(add_all(numbers)); });\n}\n',
  };
}
