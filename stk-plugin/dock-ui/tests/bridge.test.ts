// The page's side of the bridge to OBS, with a stand-in for the browser panel: commands go out one
// at a time in document.title, and OBS answers through window.stkReceive.
import { test, mock } from 'node:test';
import assert from 'node:assert/strict';

const page = { title: 'STK Test' };
Object.assign(globalThis, { document: page, window: globalThis });
const { createBridge, TITLE_PREFIX } = await import('../src/lib/bridge.ts');

type Command =
  | { type: 'setLocked'; id: string; locked: boolean }
  | { type: 'setEnabled'; id: string; enabled: boolean }
  | { type: 'save'; id: string; streamKey: string };
const { connect, send } = createBridge<Command, { streaming: boolean }>();

const receive = (message: unknown) => (globalThis as any).stkReceive(message);
const sent = () => JSON.parse(page.title.slice(TITLE_PREFIX.length));
const ack = (error?: string) => receive({ type: 'ack', seq: sent().seq, error });

// One file, one bridge: the tests run in order and share it.
const states: unknown[] = [];

test('connecting says ready and passes on state', () => {
  connect((state) => states.push(state));
  assert.equal(sent().type, 'ready');
  ack();
  receive({ type: 'state', state: { streaming: false } });
  assert.deepEqual(states, [{ streaming: false }]);
});

test('the page gets its own title back once OBS has read a command', () => {
  assert.equal(page.title, 'STK Test');
});

test('commands wait for the one before to be answered', async () => {
  const first = send({ type: 'setLocked', id: 'twitch', locked: true });
  const second = send({ type: 'setLocked', id: 'kick', locked: true });
  assert.equal(sent().id, 'twitch');
  ack();
  assert.equal(await first, undefined);
  assert.equal(sent().id, 'kick');
  ack('Unlock Kick first.');
  assert.equal(await second, 'Unlock Kick first.');
});

test('a stream key does not stay in the title once OBS has read it', async () => {
  const saving = send({ type: 'save', id: 'twitch', streamKey: 'live_123' });
  assert.equal(sent().streamKey, 'live_123');
  ack();
  await saving;
  assert.ok(!page.title.includes('live_123'));
  assert.ok(!page.title.startsWith(TITLE_PREFIX));
});

test('a command OBS never answers fails, and its late answer is ignored', async () => {
  mock.timers.enable({ apis: ['setTimeout'] });
  try {
    const waiting = send({ type: 'setEnabled', id: 'twitch', enabled: true });
    const lateSeq = sent().seq;
    const next = send({ type: 'setEnabled', id: 'kick', enabled: true });
    mock.timers.tick(5000);
    assert.equal(await waiting, 'OBS did not respond. Try again.');
    assert.equal(sent().id, 'kick');
    receive({ type: 'ack', seq: lateSeq, error: 'late' });
    assert.equal(sent().id, 'kick');
    ack();
    assert.equal(await next, undefined);
  } finally {
    mock.timers.reset();
  }
});
