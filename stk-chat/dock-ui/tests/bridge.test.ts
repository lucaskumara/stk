// The page's side of the bridge to OBS, with a stand-in for the browser panel: commands go out one
// at a time in document.title, and OBS answers through window.stkReceive.
import { test, mock } from 'node:test';
import assert from 'node:assert/strict';

const page = { title: '' };
Object.assign(globalThis, { document: page, window: globalThis });
const { connect, send, TITLE_PREFIX } = await import('../src/lib/bridge.ts');

const receive = (message: unknown) => (globalThis as any).stkReceive(message);
const sent = () => JSON.parse(page.title.slice(TITLE_PREFIX.length));
const ack = (error?: string) => receive({ type: 'ack', seq: sent().seq, error });

// One file, one bridge: the tests run in order and share it.
const states: unknown[] = [];

test('connecting says ready and passes on state', () => {
  connect((state) => states.push(state));
  assert.equal(sent().type, 'ready');
  ack();
  receive({ type: 'state', state: { layout: 'tabs' } });
  assert.deepEqual(states, [{ layout: 'tabs' }]);
});

test('commands wait for the one before to be answered', async () => {
  const first = send({ type: 'selectTab', id: 'twitch' });
  const second = send({ type: 'setLocked', id: 'kick', locked: false });
  assert.equal(sent().type, 'selectTab');
  ack();
  assert.equal(await first, undefined);
  assert.equal(sent().id, 'kick');
  ack('Unlock Kick first.');
  assert.equal(await second, 'Unlock Kick first.');
});

test('a command OBS never answers fails, and its late answer is ignored', async () => {
  mock.timers.enable({ apis: ['setTimeout'] });
  try {
    const waiting = send({ type: 'setLayout', layout: 'side' });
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
