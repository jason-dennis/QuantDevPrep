import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { defineConfig } from 'vitest/config';

export default defineConfig({
  test: {
    include: ['tests/**/*.test.ts'], testTimeout: 180_000, hookTimeout: 90_000, maxConcurrency: 4,
    // Tests pass their own temporary folders. This keeps even a forgotten one
    // away from the real ~/.quantdevprep and the content of the repository.
    env: {
      QDP_DATA_DIR: join(tmpdir(), 'quantdevprep-test-default'), QDP_PROBLEMS_DIR: join(tmpdir(), 'quantdevprep-test-no-problems'),
      QDP_CHALLENGES_DIR: join(tmpdir(), 'quantdevprep-test-no-challenges'),
      QDP_INTERVIEWS_DIR: join(tmpdir(), 'quantdevprep-test-no-interviews'), QDP_DRILLS_DIR: join(tmpdir(), 'quantdevprep-test-no-drills'),
    },
  },
});
