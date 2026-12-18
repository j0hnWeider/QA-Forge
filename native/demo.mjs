import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

// O CTest fornece a pasta da configuração que acabou de compilar.
const bin = resolve(process.argv[2] ?? fileURLToPath(new URL('../dist/native/', import.meta.url)));
function run(name, args, input = '') {
  const executable = resolve(bin, name + (process.platform === 'win32' ? '.exe' : ''));
  const result = spawnSync(executable, args, { input, encoding: 'utf8', timeout: 10000 });
  if (result.error || result.status !== 0) {
    const detail = result.error?.message ?? (result.stderr.trim() || result.signal || result.status);
    throw new Error('Falha em ' + name + ' (' + detail + '). Confira a pasta de compilação em native/README.md.');
  }
  return result.stdout;
}

// A CPU e a memória são reais. Os pontos HTTP e os logs são sintéticos.
const samples = run('qa-monitor', [String(process.pid), '100', '5']);
const events = [100, 200, 300, 400, 500].flatMap(value => [
  { type: 'Point', metric: 'http_req_duration', data: { value } },
  { type: 'Point', metric: 'http_req_failed', data: { value: Number(value === 500) } },
  { level: value === 500 ? 'warn' : 'info' },
]);
const input = samples.trimEnd() + '\n' + events.map(event => JSON.stringify(event)).join('\n');
const report = JSON.parse(run('qa-analyze', ['-'], input));

assert.equal(report.processes[process.pid].samples, 5);
assert.ok(report.processes[process.pid].rss_peak_bytes > 0);
assert.deepEqual(report.http_ms, { samples: 5, p50: 300, p95: 480, p99: 496 });
assert.deepEqual(report.http_failures, { samples: 5, failed: 1, rate: 0.2 });
assert.deepEqual(report.logs, { info: 4, warn: 1 });
assert.equal(report.ignored, 0);
console.log(JSON.stringify(report, null, 2));
