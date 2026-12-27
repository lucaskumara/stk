import { test, type TestContext } from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync, readdirSync } from 'node:fs';
import worker, { type Env } from '../worker/index.ts';

const SAME_SITE = { 'sec-fetch-site': 'same-origin', 'cf-connecting-ip': '1.2.3.4' };

function ask(path: string, { headers = SAME_SITE, method = 'GET', isAllowed = true, spent = [] as unknown[] } = {}) {
  const env: Env = {
    YOUTUBE_API_KEY: 'KEY',
    VISITOR_LIMIT: { limit: async (options) => (spent.push(options), { success: isAllowed }) },
  };
  return worker.fetch(new Request(`https://stk.example/api/youtube/${path}`, { headers, method }), env);
}

/** Answers for YouTube, by the last part of the API path, and records each call. */
function mockYouTube(t: TestContext, answers: Record<string, () => Response>) {
  const calls: string[] = [];
  t.mock.method(globalThis, 'fetch', async (address: string, init: RequestInit) => {
    const url = new URL(address);
    assert.equal(url.host, 'youtube.googleapis.com');
    assert.deepEqual(init.headers, { 'x-goog-api-key': 'KEY', referer: 'https://stk.streamtoolkit.workers.dev/' });
    calls.push(url.pathname.replace('/youtube/v3/', '') + url.search);
    return answers[url.pathname.split('/').at(-1)!]();
  });
  return calls;
}

test('a channel is looked up by handle or id, and may not exist', async (t) => {
  const items = [{ id: 'UCa', contentDetails: { relatedPlaylists: { uploads: 'UUa' } } }];
  const answers = [Response.json({ items }), Response.json({})];
  const calls = mockYouTube(t, { channels: () => answers.shift()! });
  assert.deepEqual(await (await ask('channel?name=@ann')).json(), { id: 'UCa', uploads: 'UUa' });
  assert.equal(await (await ask('channel?name=UCb')).json(), null);
  assert.deepEqual(calls, ['channels?part=contentDetails&forHandle=%40ann', 'channels?part=contentDetails&id=UCb']);
});

test('only a stream that has started and not ended counts as live', async (t) => {
  const streams = [
    { activeLiveChatId: 'waiting' },
    { activeLiveChatId: 'over', actualStartTime: 'x', actualEndTime: 'y' },
    { activeLiveChatId: 'chat', actualStartTime: 'x' },
  ];
  const calls = mockYouTube(t, {
    playlistItems: () => Response.json({ items: [{ contentDetails: { videoId: 'v1' } }, { contentDetails: { videoId: 'v2' } }] }),
    search: () => Response.json({ items: [] }),
    videos: () => Response.json({ items: streams.map((liveStreamingDetails) => ({ liveStreamingDetails })) }),
  });
  assert.equal(await (await ask('live?uploads=UUa')).json(), 'chat');
  assert.equal(await (await ask('search?channel=UCa')).json(), null);
  assert.deepEqual(calls.map((call) => call.split('?')[0]), ['playlistItems', 'videos', 'search']);
});

test('chat is passed on as it arrives, from the page asked for', async (t) => {
  let push!: ReadableStreamDefaultController<Uint8Array>;
  const body = new ReadableStream<Uint8Array>({ start: (controller) => void (push = controller) });
  const calls = mockYouTube(t, { stream: () => new Response(body) });
  const response = await ask('chat?id=chat&pageToken=t1');
  const reader = response.body!.getReader();
  push.enqueue(new TextEncoder().encode('[{'));
  assert.equal(new TextDecoder().decode((await reader.read()).value), '[{');
  assert.equal(response.headers.get('cache-control'), 'no-store, no-transform');
  assert.match(calls[0], /liveChatId=chat&pageToken=t1$/);
});

test("YouTube's refusals keep their status and reason, never its wording or the key", async (t) => {
  const error = { message: 'project 123 with KEY', errors: [{ reason: 'quotaExceeded' }] };
  mockYouTube(t, {
    stream: () => Response.json({ error }, { status: 403 }),
    channels: () => { throw new TypeError('KEY failed'); },
  });
  const refused = await ask('chat?id=chat');
  assert.deepEqual([refused.status, await refused.json()], [403, { reason: 'quotaExceeded' }]);
  const unreachable = await ask('channel?name=@a');
  assert.deepEqual([unreachable.status, await unreachable.json()], [502, { reason: 'unreachable' }]);
});

test('nothing is spent on other sites, unknown paths, bad requests or a visitor over the limit', async (t) => {
  const calls = mockYouTube(t, {});
  const statuses = [
    ask('channel?name=@a', { headers: { ...SAME_SITE, 'sec-fetch-site': 'cross-site' } }),
    ask('channel?name=@a', { headers: { 'cf-connecting-ip': '1.2.3.4' } as typeof SAME_SITE }),
    ask('videos?id=a'),
    ask('channel?name=@a', { method: 'POST' }),
    ask('channel'),
    ask('channel?name=@a', { isAllowed: false }),
  ];
  assert.deepEqual((await Promise.all(statuses)).map((response) => response.status), [403, 403, 404, 405, 400, 429]);
  assert.deepEqual(calls, []);
});

test('each visitor is limited by the quota they spend', async (t) => {
  mockYouTube(t, { stream: () => Response.json([]), channels: () => Response.json({}) });
  const spent: unknown[] = [];
  await ask('channel?name=@a', { spent });
  await ask('chat?id=chat', { spent });
  assert.deepEqual(spent, [{ key: '1.2.3.4', delta: 1 }, { key: '1.2.3.4', delta: 5 }]);
});

test("the pages hold no key: nothing in src reads a build variable or calls YouTube's API", () => {
  const files = readdirSync('src', { recursive: true, withFileTypes: true }).filter((entry) => entry.isFile() && /\.(ts|svelte)$/.test(entry.name));
  assert.ok(files.length > 10);
  for (const { parentPath, name } of files) {
    assert.doesNotMatch(readFileSync(`${parentPath}/${name}`, 'utf8'), /import\.meta\.env\.VITE_|googleapis\.com|x-goog-api-key/, name);
  }
});
