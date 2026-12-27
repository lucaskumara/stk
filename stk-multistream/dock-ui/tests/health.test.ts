import assert from 'node:assert/strict';
import { test } from 'node:test';
import { healthStatus } from '../src/lib/health.ts';

test('no frames sent yet shows nothing', () => {
  assert.equal(healthStatus({ kbps: 0, dropped: 0, total: 0 }), null);
});

test('formats bitrate and drop share', () => {
  const s = healthStatus({ kbps: 6000, dropped: 12, total: 3000 })!;
  assert.equal(s.text, '6.0 Mbps, 0.4% dropped');
  assert.equal(s.alert, false);
  assert.equal(s.title, '12 of 3000 frames dropped');
});

test('alerts only above 5% dropped', () => {
  assert.equal(healthStatus({ kbps: 1, dropped: 5, total: 100 })!.alert, false);
  assert.equal(healthStatus({ kbps: 1, dropped: 6, total: 100 })!.alert, true);
});
