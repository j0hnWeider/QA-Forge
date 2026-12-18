import { spawnSync } from 'node:child_process';
import { performance } from 'node:perf_hooks';
import assert from 'node:assert/strict';

const [, , executable, count = '100000'] = process.argv;
const n = Number(count);
assert.ok(executable && Number.isInteger(n) && n > 0 && n <= 1000000);
const input = Buffer.from(Array.from({ length: n }, (_, i) => JSON.stringify({
  type: 'Point', metric: 'http_req_duration', data: { value: i * 7919 % 1000 },
})).join('\n'));

function measure() {
  const start = performance.now();
  const r = spawnSync(executable, ['-'], { input, timeout: 120000 });
  const ms = performance.now() - start;
  assert.ifError(r.error);
  assert.equal(r.status, 0, String(r.stderr));
  assert.equal(JSON.parse(r.stdout).http_ms.samples, n);
  return ms;
}
measure();
const times = Array.from({ length: 5 }, measure).sort((a, b) => a - b);
console.log(JSON.stringify({ samples: n, median_ms: times[2], rows_per_sec: Math.round(n * 1000 / times[2]) }));
