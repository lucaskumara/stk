import assert from 'node:assert/strict';
import { test } from 'node:test';
import type { ChatState } from '../src/lib/types.ts';
import { chooseView, pickActive } from '../src/lib/view.ts';

const chat = (id: ChatState['id']) => ({ id }) as ChatState;
const tabs = [chat('twitch'), chat('kick')];

test('the saved tab is active, else the first', () => {
  assert.equal(pickActive(tabs, 'kick')?.id, 'kick');
  assert.equal(pickActive(tabs, 'youtube')?.id, 'twitch');
  assert.equal(pickActive(tabs, null)?.id, 'twitch');
  assert.equal(pickActive([], 'kick'), null);
});

test('the view follows what is loaded, open and set up', () => {
  const ready = { loaded: true, settingsOpen: false, anyConfigured: true, hasActive: true };
  assert.equal(chooseView(ready), 'chats');
  assert.equal(chooseView({ ...ready, hasActive: false }), 'allOff');
  assert.equal(chooseView({ ...ready, anyConfigured: false, hasActive: false }), 'firstRun');
  assert.equal(chooseView({ ...ready, settingsOpen: true }), 'settings');
  assert.equal(chooseView({ ...ready, loaded: false, settingsOpen: true }), 'loading');
});
