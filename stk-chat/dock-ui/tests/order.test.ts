import assert from 'node:assert/strict';
import { test } from 'node:test';
import { reorder } from '../src/lib/order.ts';

const ids = ['a', 'b', 'c'];

test('moves an item forward and back', () => {
  assert.deepEqual(reorder(ids, 'a', 2), ['b', 'c', 'a']);
  assert.deepEqual(reorder(ids, 'c', 0), ['c', 'a', 'b']);
  assert.deepEqual(reorder(ids, 'b', 1), ['a', 'b', 'c']);
});

test('keeps the target within the list', () => {
  assert.deepEqual(reorder(ids, 'a', 99), ['b', 'c', 'a']);
  assert.deepEqual(reorder(ids, 'c', -5), ['c', 'a', 'b']);
});

test('does not change the list it is given', () => {
  reorder(ids, 'a', 2);
  assert.deepEqual(ids, ['a', 'b', 'c']);
});
