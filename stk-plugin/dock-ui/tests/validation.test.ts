// The form's quick checks. They mirror Validation:: in src/destination-config.hpp, whose own checks
// are in tests/plugin-tests.cpp; the same inputs should pass or fail in both.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { checkServerUrl, checkStreamKey } from '../src/multistream/validation.ts';

test('stream keys', () => {
  assert.equal(checkStreamKey('live_123_abcDEF'), '');
  assert.notEqual(checkStreamKey(''), '');
  assert.notEqual(checkStreamKey('a'.repeat(513)), '');
  assert.notEqual(checkStreamKey('abc live=1'), '');
  assert.notEqual(checkStreamKey('abc\n'), '');
  assert.notEqual(checkStreamKey('abcé'), '');
});

test('server URLs', () => {
  assert.equal(checkServerUrl('rtmps://fa723fc1b171.global-contribute.live-video.net/app'), '');
  assert.equal(checkServerUrl('RTMP://example.com/live'), '');
  assert.notEqual(checkServerUrl(''), '');
  assert.notEqual(checkServerUrl('https://example.com/live'), '');
  assert.notEqual(checkServerUrl('rtmp://'), '');
  assert.notEqual(checkServerUrl('rtmp://example.com/live app'), '');
});
