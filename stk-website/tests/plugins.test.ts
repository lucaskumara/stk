// How the page picks each plugin's download from the repo's releases. The build serves those
// releases as `virtual:releases`; here a module hook serves this fixed list instead.
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { registerHooks } from 'node:module';

// Newest first, as GitHub lists them and the build passes them on.
const releases = [
  { tag: 'chat-v0.2.0', notesUrl: 'https://example.com/chat-0.2.0', zip: null },
  {
    tag: 'multistream-v1.3.0',
    notesUrl: 'https://example.com/ms-1.3.0',
    zip: { url: 'https://example.com/ms-1.3.0.zip', bytes: 2_621_440 },
  },
  {
    tag: 'multistream-v1.2.0',
    notesUrl: 'https://example.com/ms-1.2.0',
    zip: { url: 'https://example.com/ms-1.2.0.zip', bytes: 512 },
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

const byName = (name: string) => plugins.find((p) => p.name === name)!;

test('each plugin gets its newest release by tag prefix', () => {
  const multistream = byName('STK Multistream').latest!;
  assert.equal(multistream.version, '1.3.0');
  assert.equal(multistream.notesUrl, 'https://example.com/ms-1.3.0');
  assert.deepEqual(multistream.download, { url: 'https://example.com/ms-1.3.0.zip', size: '2.5 MB' });
});

test('a release without a zip has notes but no download', () => {
  const chat = byName('STK Chat').latest!;
  assert.equal(chat.version, '0.2.0');
  assert.equal(chat.download, null);
});

test('every plugin in the catalogue is listed', () => {
  assert.deepEqual(
    plugins.map((p) => p.name),
    ['STK Multistream', 'STK Chat'],
  );
});
