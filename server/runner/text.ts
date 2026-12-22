import type { JobResult } from './types.ts';

const indent = (text: string): string => text.trimEnd().split('\n').map((l) => `      ${l}`).join('\n');

/** A job result as plain text, for terminals and for failed imports. */
export function formatResult(result: JobResult): string {
  const out: string[] = [];
  const log = (line: string): void => { out.push(line); };
  const { compile, tests, sanitizers, bench } = result;
  log(`${result.language === 'python' ? 'Syntax check' : 'Compile'}: ${compile.ok ? 'ok' : 'FAILED'} (${compile.command})`);
  for (const d of compile.diagnostics) {
    log(`  ${d.kind} ${d.file ? `${d.file}:${d.line}:${d.column} ` : ''}${d.message}`);
    if (d.detail) log(indent(d.detail));
  }
  if (compile.ok) log('\nTests:');
  for (const t of tests) {
    log(`  ${t.status.padEnd(8)} ${t.name}${t.hidden ? ' (hidden)' : ''}${t.ms === null ? '' : `  ${t.ms.toFixed(2)} ms`}`);
    if (t.message) log(`      ${t.message}`);
    for (const f of t.failures) {
      log(`      ${f.file}:${f.line}  ${f.expression}`);
      if (f.expected !== undefined) log(`      expected ${f.expected}\n      actual   ${f.actual}`);
      if (f.table) {
        log(`      columns  ${f.table.columns.join(', ')}`);
        log(`      expected ${JSON.stringify(f.table.expected)}\n      actual   ${JSON.stringify(f.table.actual)}`);
      }
    }
  }
  if (result.kind === 'submit' && sanitizers && bench) {
    log('\nSanitizers:');
    for (const [name, s] of Object.entries(sanitizers)) {
      log(`  ${name.padEnd(6)} ${s.status}${s.message ? `: ${s.message}` : ''}`);
      for (const r of s.reports) {
        log(`    ${r.title}${r.file ? ` at ${r.file}:${r.line}` : ''}, seen in ${r.tests.join(', ')}`);
        log(indent(r.text));
      }
    }
    const m = bench.metrics;
    log(`\nBenchmark: ${m
      ? `${m.description}\n  p50 ${m.p50Ns.toFixed(1)} ns, p99 ${m.p99Ns.toFixed(1)} ns, ${(m.opsPerSecond / 1e6).toFixed(1)} M ops/s`
      : `${bench.status}${bench.message ? `: ${bench.message}` : ''}`}`);
  }
  log(`\n${result.passed ? 'PASSED' : 'NOT PASSED'} in ${(result.ms / 1000).toFixed(1)} s`);
  return out.join('\n');
}
