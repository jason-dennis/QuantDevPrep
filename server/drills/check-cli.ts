// Checks the format of all drills: npm run check-drills
import { drillsDir } from '../paths.ts';
import { formatIssues } from '../problems/bundled.ts';
import { loadDrills } from './load.ts';

const { sections, scenarios, problems, broken } = await loadDrills(drillsDir());
for (const { title, questions } of sections) console.log(`passed  quiz, ${title}: ${questions.length} questions`);
if (scenarios.length > 0) console.log(`passed  structures: ${scenarios.length} scenarios`);
if (problems.length > 0) console.log(`passed  probability: ${problems.length} problems`);
for (const { file, issues } of broken) console.log(`FAILED  ${file}:\n${formatIssues(issues, '(file)')}`);
const passed = sections.length + Number(scenarios.length > 0) + Number(problems.length > 0);
console.log(`\n${passed + broken.length} files checked, ${passed} passed, ${broken.length} failed`);
if (broken.length > 0 || passed === 0) process.exitCode = 1;
