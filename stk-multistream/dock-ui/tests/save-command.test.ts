import { test } from 'node:test';
import assert from 'node:assert/strict';
import { fieldsToSave } from '../src/lib/save-command.ts';

const SERVER = 'rtmps://example.com/app';
const kick = { configured: true, needsServer: true };
const newKick = { configured: false, needsServer: true };
const youtube = { configured: true, needsServer: false };

test('an empty field on a set-up platform keeps what is saved', () => {
  assert.deepEqual(fieldsToSave(kick, { server: '', key: '  ' }), { fields: {}, error: '' });
  assert.deepEqual(fieldsToSave(kick, { server: '', key: ' new ' }).fields, { streamKey: 'new' });
  assert.deepEqual(fieldsToSave(kick, { server: SERVER, key: '' }).fields, { serverUrl: SERVER });
});

test('a new platform needs every field', () => {
  assert.notEqual(fieldsToSave(newKick, { server: '', key: 'new' }).error, '');
  assert.notEqual(fieldsToSave(newKick, { server: SERVER, key: '' }).error, '');
  assert.equal(fieldsToSave(newKick, { server: SERVER, key: 'new' }).error, '');
});

test('a platform with a fixed server never sends one', () => {
  assert.deepEqual(fieldsToSave(youtube, { server: SERVER, key: 'new' }).fields, { streamKey: 'new' });
});

test('typed values are checked', () => {
  assert.notEqual(fieldsToSave(youtube, { server: '', key: 'a b' }).error, '');
  assert.notEqual(fieldsToSave(kick, { server: 'https://example.com', key: '' }).error, '');
});
