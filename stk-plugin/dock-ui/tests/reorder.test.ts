import { test } from 'node:test';
import assert from 'node:assert/strict';
import { reorder } from '../src/lib/reorder.ts';

const items = [{ id: 'twitch' }, { id: 'youtube' }, { id: 'kick' }];
const ids = (list: { id: string }[]) => list.map((i) => i.id);

test('reorder moves an item to the index it was dropped at', () => {
  assert.deepEqual(ids(reorder(items, 'kick', 0)), ['kick', 'twitch', 'youtube']);
  assert.deepEqual(ids(reorder(items, 'twitch', 2)), ['youtube', 'kick', 'twitch']);
  assert.deepEqual(ids(reorder(items, 'youtube', 1)), ['twitch', 'youtube', 'kick']);
});

test('reorder clamps the index and leaves the input alone', () => {
  assert.deepEqual(ids(reorder(items, 'twitch', 99)), ['youtube', 'kick', 'twitch']);
  assert.deepEqual(ids(reorder(items, 'kick', -5)), ['kick', 'twitch', 'youtube']);
  assert.deepEqual(ids(reorder(items, 'nope', 0)), ['twitch', 'youtube', 'kick']);
  assert.deepEqual(ids(items), ['twitch', 'youtube', 'kick']);
});
