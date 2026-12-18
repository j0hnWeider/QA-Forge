import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdtempSync, writeFileSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const [, , monitor, analyze] = process.argv;
function run(cmd, args, input = '', expected = 0) {
  const r = spawnSync(cmd, args, { input, encoding: 'utf8', timeout: 10000 });
  assert.ifError(r.error);
  assert.equal(r.status, expected, r.stderr);
  assert.ok(!r.stderr.includes('PRIVATE') && !r.stdout.includes('PRIVATE'));
  return r.stdout;
}

const captured = run(monitor, [String(process.pid), '30', '3']);
const actual = JSON.parse(run(analyze, ['-'], captured)).processes[process.pid];
assert.equal(actual.samples, 3);
assert.ok(actual.cpu_avg_pct >= 0 && actual.rss_peak_bytes > 0);
for (const args of [[], ['0'], ['-1'], ['12x'], ['1','9'], ['1','10','0']])
  run(monitor, args, '', 2);

const point = (metric, value) => ({ type: 'Point', metric, data: { value } });
const resource = (pid, interval_ms, cpu_pct, rss_bytes) =>
  ({ type: 'resource', pid, interval_ms, cpu_pct, rss_bytes });
const dir = mkdtempSync(join(tmpdir(), 'qa-forge-'));
try {
  const file = join(dir, 'k6.jsonl');
  writeFileSync(file, [
    { type: 'Metric' }, point('http_req_duration', 300), point('http_req_duration', 100),
    point('http_req_failed', 0), point('http_req_failed', 1), point('vus', 5),
  ].map(v => JSON.stringify(v)).join('\n'));
  const data = [
    resource(1, 100, 120, 100), resource(1, 300, 20, 50), resource(2, 100, 0, 40),
    { level: 'ERROR', message: 'PRIVATE' }, { level: 'warning' }, { level: 'PRIVATE' },
  ].map(v => JSON.stringify(v)).join('\r\n');
  const result = JSON.parse(run(analyze, [file, '-'], data));
  assert.deepEqual(result.http_ms, { samples: 2, p50: 200, p95: 290, p99: 298 });
  assert.deepEqual(result.http_failures, { failed: 1, samples: 2, rate: 0.5 });
  assert.deepEqual(result.logs, { error: 1, warn: 1, other: 1 });
  assert.equal(result.ignored, 2);
  assert.equal(result.processes[2].samples, 1);
  assert.deepEqual(result.processes[1], {
    samples: 2, cpu_avg_pct: 45, cpu_peak_pct: 120, rss_peak_bytes: 100,
  });
  run(analyze, [join(dir, 'missing')], '', 1);
} finally {
  rmSync(dir, { recursive: true });
}

for (const bad of ['', 'PRIVATE{', '{}', '{"level":"info"}\n{',
  JSON.stringify(point('http_req_duration', -1)), JSON.stringify(point('http_req_failed', 2)),
  JSON.stringify(resource(1, 0, 0, 0)), JSON.stringify(resource(1, 1, '0', 0))])
  assert.equal(run(analyze, ['-'], bad, 1), '');
console.log('Native integration tests passed');
