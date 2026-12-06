// How the page picks each plugin's download from the repo's releases. The build serves those
// releases as `virtual:releases`; here a module hook serves this fixed list instead.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';

// Newest first, as GitHub lists them and the build passes them on.
const releases = [
  { tag: 'stk-v0.3.0', notesUrl: 'https://example.com/stk-0.3.0', zip: null },
  {
    tag: 'stk-v0.2.0',
    notesUrl: 'https://example.com/stk-0.2.0',
    zip: { url: 'https://example.com/stk-0.2.0.zip', bytes: 2_621_440 },
  },
  {
    tag: 'multistream-v1.3.0',
    notesUrl: 'https://example.com/ms-1.3.0',
    zip: { url: 'https://example.com/ms-1.3.0.zip', bytes: 512 },
  },
];

registerHooks({
  resolve: (specifier, context, next) =>
    specifier === 'virtual:releases'
      ? { url: 'data:text/javascript,export const releases = globalThis.testReleases;', shortCircuit: true }
      : next(specifier, context),
});
Object.assign(globalThis, { testReleases: releases });
const { plugins } = await import('../src/plugins.ts');

const stk = () => plugins.find((p) => p.name === 'STK')!;

test('the plugin gets its newest release by tag prefix, even one without a zip', () => {
  const latest = stk().latest!;
  assert.equal(latest.version, '0.3.0');
  assert.equal(latest.notesUrl, 'https://example.com/stk-0.3.0');
  assert.equal(latest.download, null);
});

test('releases of the old separate plugins are not offered', () => {
  assert.deepEqual(
    plugins.map((p) => p.name),
    ['STK'],
  );
});
