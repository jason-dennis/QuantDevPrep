/** The Python counterpart of the dummy problem. It needs no packages. It is never bundled. */
export function pythonManifest() {
  return {
    formatVersion: 1,
    language: 'python',
    id: 'dummy-basket',
    title: 'Dummy Basket',
    category: 'Python Test Only',
    difficulty: 'Medium',
    mode: 'multi',
    checks: { asan: false, ubsan: false, tsan: false, benchmark: false },
    readOnly: ['fruit.py'],
    stages: [{ title: 'Count fruit' }, { title: 'Sum the prices' }],
  };
}

const count = 'from fruit import FRUIT\n\n\ndef count(names):\n    """Counts the names that are fruit."""\n    return sum(name in FRUIT for name in names)\n';

export function pythonFiles(): Record<string, string> {
  return {
    'problem.json': JSON.stringify(pythonManifest(), null, 2),
    'starter/fruit.py': 'FRUIT = {"apple", "pear"}\n',
    'starter/basket.py': 'def count(names):\n    # TODO\n    return 0\n',
    'support/samples.py': 'NAMES = ["apple", "stone", "pear"]\n',
    'stages/01/description.md': 'Write `count(names)`. It returns how many names are fruit.\n',
    'stages/01/tests/visible.py': 'from basket import count\nfrom qdp_test import check_eq\nfrom samples import NAMES\n\n\ndef test_counts_fruit():\n    print("counting")\n    check_eq(count(NAMES), 2)\n\n\ndef test_empty():\n    check_eq(count([]), 0)\n',
    'stages/01/tests/hidden.py': 'from basket import count\nfrom qdp_test import check_eq\n\n\ndef test_secret_stones():\n    check_eq(count(["stone", "pear"]), 1)\n',
    'stages/01/hints/1.md': 'Use `in`.',
    'stages/01/solution/basket.py': count,
    'stages/02/description.md': 'Now add `total(prices)`, the sum of all prices.\n',
    'stages/02/tests/visible.py': 'from basket import total\nfrom qdp_test import check_close\n\n\ndef test_total():\n    check_close(total([0.1, 0.2]), 0.3)\n',
    'stages/02/solution/basket.py': `${count}\n\ndef total(prices):\n    return sum(prices)\n`,
  };
}
