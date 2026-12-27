import { test } from 'node:test';
import assert from 'node:assert/strict';
import { FADE_PRESETS, draggedSize, hasDefaultSettings, normaliseChannel, parseConfig, resetSettings, restoreSettings, toQuery, type OverlayConfig } from '../src/lib/overlay/config.ts';
import { applyEvent, visibleMessages, MAX_MESSAGES, type ChatMessage } from '../src/lib/overlay/messages.ts';
import { isReconnect, parseTwitch } from '../src/lib/overlay/twitch.ts';
import { findChannel } from '../src/lib/overlay/lookup.ts';
import { parseKick } from '../src/lib/overlay/kick.ts';
import { connectChannels, connectKick, connectYouTube } from '../src/lib/overlay/connect.ts';
import { fetchYouTubeChannel, parseYouTube, splitObjects } from '../src/lib/overlay/youtube.ts';
import { CHAT_SPEEDS, sampleDelayMs, sampleMessage } from '../src/lib/overlay/samples.ts';

test('channels come from names or links, anything else is refused', () => {
  assert.equal(normaliseChannel('twitch', ' https://www.twitch.tv/Some_One/videos '), 'some_one');
  assert.equal(normaliseChannel('kick', 'kick.com/a-b?x=1'), 'a-b');
  assert.equal(normaliseChannel('twitch', 'a-b'), '');
  assert.equal(normaliseChannel('kick', 'https://example.com/abc'), '');
  assert.equal(normaliseChannel('youtube', 'https://www.youtube.com/@NASA/live'), '@nasa');
  assert.equal(normaliseChannel('youtube', 'NASA'), '@nasa');
  assert.equal(normaliseChannel('youtube', 'youtube.com/channel/UCLA_DiR1FfKNvjuUpBHmylQ?x=1'), 'UCLA_DiR1FfKNvjuUpBHmylQ');
  assert.equal(normaliseChannel('youtube', 'https://www.youtube.com/watch?v=-7rurBIgjgw'), '');
});

test('a config survives the link, and bad values fall back or clamp', () => {
  const config: OverlayConfig = {
    channels: { twitch: ['abc', 'def'], youtube: ['@some.one', 'UCLA_DiR1FfKNvjuUpBHmylQ'], kick: [] }, width: 500, height: 300, fontSize: 30, font: 'georgia', direction: 'down',
    background: '#102030', fadeSeconds: 0, hideBots: true, showIcons: false, showBadges: true, showTime: true,
  };
  assert.deepEqual(parseConfig(toQuery(config)), config);

  const junk = parseConfig('?twitch=%23x,abc,abc&size=9999&w=1&font=constructor&bg=red&dir=sideways');
  assert.deepEqual(
    [junk.channels.twitch, junk.fontSize, junk.width, junk.height, junk.font, junk.background, junk.direction, junk.fadeSeconds, junk.showIcons, junk.showBadges],
    [['abc'], 36, 200, 600, 'instrument', '', 'up', 30, true, false],
  );
});

test('resetting puts every setting back to its default but keeps the channels', () => {
  const channels = 'twitch=abc,def&youtube=@some.one&kick=ghi';
  const changed = parseConfig(`${channels}&w=500&h=300&size=30&font=georgia&dir=down&bg=%23102030&fade=0&bots=hide&icons=off&badges=on&time=on`);
  assert.deepEqual(resetSettings(changed), parseConfig(channels));
});

test('undoing a reset brings the settings back but keeps channels changed since', () => {
  const settings = 'w=500&h=300&size=30&bg=%23102030&bots=hide';
  const beforeReset = parseConfig(`twitch=abc&${settings}`);
  const afterReset = { ...resetSettings(beforeReset), channels: { twitch: [], youtube: [], kick: ['ghi'] } };
  assert.deepEqual(restoreSettings(beforeReset, afterReset), parseConfig(`kick=ghi&${settings}`));
});

test('settings count as default whatever the channels are', () => {
  assert.equal(hasDefaultSettings(parseConfig('twitch=abc')), true);
  assert.equal(hasDefaultSettings(parseConfig('twitch=abc&time=on')), false);
});

test('preset hide times survive the link, and so do times from older links', () => {
  for (const seconds of [...FADE_PRESETS, 45, 120]) {
    assert.equal(parseConfig(toQuery({ ...parseConfig(''), fadeSeconds: seconds })).fadeSeconds, seconds);
  }
});

test('a Twitch message is read with its emotes, counted in code points', () => {
  const event = parseTwitch(
    '@color=#FF0000;display-name=Foo;emotes=25:2-6;id=m1 :foo!foo@foo.tmi.twitch.tv PRIVMSG #chan :😀 Kappa :)',
  );
  assert.equal(event?.type, 'message');
  const { message } = event as { message: ChatMessage };
  assert.deepEqual([message.user, message.name, message.color, message.id], ['foo', 'Foo', '#FF0000', 'm1']);
  assert.deepEqual(message.parts, [
    { text: '😀 ' },
    { emote: 'Kappa', url: 'https://static-cdn.jtvnw.net/emoticons/v2/25/default/dark/2.0' },
    { text: ' :)' },
  ]);
});

test('Twitch moderation lines become removals', () => {
  assert.deepEqual(parseTwitch('@target-msg-id=m1 :tmi.twitch.tv CLEARMSG #chan :bad'), { type: 'deleteMessage', platform: 'twitch', id: 'm1' });
  assert.deepEqual(parseTwitch('@ban-duration=600 :tmi.twitch.tv CLEARCHAT #chan :foo'), { type: 'deleteUser', platform: 'twitch', user: 'foo' });
  assert.deepEqual(parseTwitch(':tmi.twitch.tv CLEARCHAT #chan'), { type: 'clear', platform: 'twitch' });
  assert.equal(parseTwitch(':tmi.twitch.tv 001 justinfan1 :Welcome'), null);
});

test('a Kick message is read with its emotes, and junk is skipped', () => {
  const data = { id: 'k1', content: 'hi [emote:37226:KEKW]', sender: { slug: 'bar', username: 'Bar', identity: { color: 'red' } } };
  const event = parseKick(JSON.stringify({ event: 'App\\Events\\ChatMessageEvent', data: JSON.stringify(data) }));
  const { message } = event as { message: ChatMessage };
  assert.equal(message.color, '');
  assert.deepEqual(message.parts, [{ text: 'hi ' }, { emote: 'KEKW', url: 'https://files.kick.com/emotes/37226/fullsize' }]);
  assert.equal(parseKick('not json'), null);
  assert.equal(parseKick('{"event":"App\\\\Events\\\\ChatMessageEvent","data":"{}"}'), null);
});

const chatMessage = (platform: 'twitch' | 'kick', id: string, channel = 'c', user = 'u', at = 0): ChatMessage =>
  ({ platform, id, channel, user, name: user, color: '', badges: [], parts: [], at });

test('removals only touch their own platform and channel, and the list is capped', () => {
  const all = [chatMessage('twitch', '1'), chatMessage('kick', '1'), chatMessage('twitch', '2', 'other')];
  assert.deepEqual(applyEvent(all, { type: 'deleteUser', platform: 'twitch', user: 'u' }, 'c'), [all[1], all[2]]);
  assert.deepEqual(applyEvent(all, { type: 'clear', platform: 'kick' }, 'c'), [all[0], all[2]]);

  const full = Array.from({ length: MAX_MESSAGES }, (_, i) => chatMessage('twitch', String(i)));
  const next = applyEvent(full, { type: 'message', message: chatMessage('twitch', 'new') }, 'd', 5);
  assert.equal(next.length, MAX_MESSAGES);
  assert.deepEqual([next.at(-1)?.id, next.at(-1)?.channel, next.at(-1)?.at], ['new', 'd', 5]);
});

test('old messages fade and bots can be hidden', () => {
  const messages = [chatMessage('twitch', '1', 'c', 'u', 0), chatMessage('twitch', '2', 'c', 'nightbot', 20_000)];
  const ids = (fadeSeconds: number, hideBots: boolean) =>
    visibleMessages(messages, { fadeSeconds, hideBots }, 30_000).map((message) => message.id);
  assert.deepEqual(ids(30, false), ['2']);
  assert.deepEqual(ids(0, true), ['1']);
});

test('a channel is found, missing, or unknown when Kick fails', async (t) => {
  const answers: Record<string, number> = { 'a-b': 200, broken: 500 };
  t.mock.method(globalThis, 'fetch', async (url: string) => {
    const status = answers[url.split('/').at(-1)!] ?? 404;
    return { ok: status === 200, status };
  });
  assert.equal(await findChannel('kick', 'a_b'), 'a-b');
  assert.equal(await findChannel('kick', 'nobody'), null);
  await assert.rejects(findChannel('kick', 'broken'));
});

test('sample chat stays in range at both ends of the random source', () => {
  for (const random of [() => 0, () => 0.999999]) {
    const message = sampleMessage(7, random);
    assert.ok(message.name && message.parts.length === 1 && 'text' in message.parts[0] && message.parts[0].text);
  }
  const gaps = CHAT_SPEEDS.map((speed) => [sampleDelayMs(speed, () => 0), sampleDelayMs(speed, () => 1)]);
  assert.deepEqual(gaps, [[5000, 10000], [2000, 5000], [200, 2000]]);
});

test('dragging the preview corner resizes the overlay, within its limits', () => {
  const start = { width: 400, height: 600 };
  // The preview is centered, so its corner moves half as far as the width grows.
  assert.deepEqual(draggedSize(start, { x: 50, y: -100 }, 1), { width: 500, height: 500 });
  // Shown at half size, the same drag covers twice as many of the overlay's pixels.
  assert.deepEqual(draggedSize(start, { x: 50, y: 100 }, 0.5), { width: 600, height: 800 });
  assert.deepEqual(draggedSize(start, { x: 0.3, y: 0.3 }, 1), { width: 401, height: 600 });
  assert.deepEqual(draggedSize(start, { x: 9999, y: 9999 }, 1), { width: 1920, height: 1080 });
  assert.deepEqual(draggedSize(start, { x: -9999, y: -9999 }, 1), { width: 200, height: 100 });
});

test('Twitch badges are its known roles', () => {
  const twitch = parseTwitch('@badges=moderator/1,constructor/1,bits/100 :a!a@a PRIVMSG #c :hi') as { message: ChatMessage };
  assert.deepEqual(twitch.message.badges.map((badge) => badge.label), ['moderator']);
});

function kickBadges(identity: object, months = [1, 3, 6]) {
  const data = { id: 'k', content: 'hi', sender: { slug: 'a', username: 'A', identity } };
  const art = months.map((count) => ({ months: count, badge_image: { src: `sub${count}` } }));
  const event = parseKick(JSON.stringify({ event: 'App\\Events\\ChatMessageEvent', data }), art) as { message: ChatMessage };
  return event.message.badges;
}

test('Kick badges come in the order Kick shows them, without the ones switched off, four at most', () => {
  const v2 = (name: string, sort_order: number, selected?: boolean) => ({ name, sort_order, selected, image_url: `${name}.png` });
  const role = (type: string, sort_order: number, active?: boolean) => ({ type, text: type, sort_order, active });
  const labels = (badges: object[], badges_v2: object[]) => kickBadges({ badges, badges_v2 }).map((badge) => badge.label);

  assert.deepEqual(labels([role('subscriber', 9), role('sub_gifter', 8)], [v2('goat', 4, true), v2('level', 1, true)]), ['level', 'goat', 'sub_gifter', 'subscriber']);
  assert.deepEqual(labels([role('vip', 11, false), role('moderator', 12)], [v2('ghost', 4, false)]), ['moderator']);
  assert.deepEqual(labels([role('moderator', 12), role('verified', 14)], [v2('a', 1), v2('b', 2), v2('c', 3)]), ['a', 'b', 'c', 'moderator']);
  // One without a place goes last.
  assert.deepEqual(labels([{ type: 'vip', text: 'vip' }, role('moderator', 12)], []), ['moderator', 'vip']);
});

test('Kick roles are drawn, subscribers with the channel art they have earned', () => {
  const roles = ['broadcaster', 'moderator', 'vip', 'og', 'founder', 'sub_gifter', 'staff', 'sidekick', 'verified', 'bot'];
  for (const type of roles) assert.match(kickBadges({ badges: [{ type, text: type }] })[0].url ?? '', /^data:image\/svg\+xml,/, type);
  assert.deepEqual(kickBadges({ badges: [{ type: 'constructor', text: 'New role' }] }), [{ label: 'New role' }]);

  const subscriber = (count: number) => ({ badges: [{ type: 'subscriber', text: 'Subscriber', count }] });
  assert.equal(kickBadges(subscriber(4))[0].url, 'sub3');
  // A channel without its own art gets Kick's standard badge.
  assert.match(kickBadges(subscriber(4), [])[0].url ?? '', /^data:image/);
});

test('a JSON array is split into objects however its chunks fall', () => {
  const pages = [{ a: '}{"\\' }, { b: { c: [1, { d: 2 }] } }];
  const text = JSON.stringify(pages, null, 1);
  for (let cut = 0; cut <= text.length; cut++) {
    const first = splitObjects(text.slice(0, cut));
    const second = splitObjects(first.rest + text.slice(cut));
    assert.deepEqual([...first.objects, ...second.objects], pages);
  }
});

const youtubeText = (id: string, text: string) => ({
  id,
  snippet: { type: 'textMessageEvent', displayMessage: text },
  authorDetails: { channelId: 'UCa', displayName: '@Ann' },
});

test('YouTube items become messages and removals', () => {
  const event = parseYouTube(youtubeText('m1', 'hi')) as { message: ChatMessage };
  assert.deepEqual([event.message.user, event.message.name, event.message.badges, event.message.parts], ['UCa', 'Ann', [], [{ text: 'hi' }]]);
  assert.deepEqual(parseYouTube({ id: 'm1', snippet: { type: 'tombstone' } }), { type: 'deleteMessage', platform: 'youtube', id: 'm1' });
  const ban = { type: 'userBannedEvent', userBannedDetails: { bannedUserDetails: { channelId: 'UCa' } } };
  assert.deepEqual(parseYouTube({ id: 'b', snippet: ban }), { type: 'deleteUser', platform: 'youtube', user: 'UCa' });
  assert.equal(parseYouTube({ id: 'p', snippet: { type: 'pollEvent' } }), null);
});

/** The message from an author with these of the API's role flags. The API sends the others as false. */
function youtubeMessageFrom(...roles: string[]): ChatMessage {
  const flags = Object.fromEntries(['isVerified', 'isChatOwner', 'isChatSponsor', 'isChatModerator'].map((flag) => [flag, roles.includes(flag)]));
  const item = youtubeText('m', 'hi');
  return (parseYouTube({ ...item, authorDetails: { ...item.authorDetails, ...flags } }) as { message: ChatMessage }).message;
}

test('each YouTube role is drawn as its own badge, never left as text', () => {
  const labels = { isChatModerator: 'Moderator', isChatSponsor: 'Member', isVerified: 'Verified' };
  const images = Object.entries(labels).map(([role, label]) => {
    const { badges, isHighlighted } = youtubeMessageFrom(role);
    assert.deepEqual(badges.map((badge) => badge.label), [label]);
    assert.match(badges[0].url ?? '', /^data:image\/svg\+xml,/, label);
    assert.ok(!isHighlighted, label);
    return badges[0].url;
  });
  assert.equal(new Set(images).size, images.length);

  assert.deepEqual(youtubeMessageFrom().badges, []);
  assert.deepEqual(youtubeMessageFrom(...Object.keys(labels)).badges.map((badge) => badge.label), Object.values(labels));
});

test("a YouTube channel's owner has a highlighted name instead of a badge, as on YouTube", () => {
  const owner = youtubeMessageFrom('isChatOwner', 'isVerified');
  assert.equal(owner.isHighlighted, true);
  assert.deepEqual(owner.badges.map((badge) => badge.label), ['Verified']);
});

test('every sample chatter has drawn badges', () => {
  for (let step = 0; step < 100; step++) {
    const { name, badges } = sampleMessage(step, () => step / 100);
    for (const badge of badges) assert.ok(badge.url, `${name}: ${badge.label}`);
  }
});

const refusal = (status: number, reason: string) => Response.json({ reason }, { status });

/** The part of an address after the server's YouTube path. */
const youtubeCall = (address: string) => address.replace('/api/youtube/', '');

test('YouTube: the live chat is found and followed, skipping what was said before', async (t) => {
  t.mock.timers.enable({ apis: ['setTimeout', 'Date'] });
  const calls: string[] = [];
  const connectedAt: number[] = [];
  const pages = [
    { items: [youtubeText('old', 'before')], nextPageToken: 't1' },
    { items: [youtubeText('new', 'now')], nextPageToken: 't2' },
  ];
  t.mock.method(globalThis, 'fetch', async (address: string) => {
    const call = youtubeCall(address);
    calls.push(call);
    if (call.startsWith('channel')) return Response.json({ id: 'UCa', uploads: 'UUa' });
    if (call.startsWith('live')) return Response.json('chat');
    connectedAt.push(Date.now());
    return call.includes('pageToken') ? refusal(403, 'quotaExceeded') : Response.json(pages);
  });

  const texts: unknown[] = [];
  const ended = connectYouTube('@ann', (event) => texts.push(event.type === 'message' && event.message.parts), new AbortController().signal);
  const rejected = assert.rejects(ended, /limit for today is used up/);
  while (calls.length < 4) {
    await new Promise((resolve) => setImmediate(resolve));
    t.mock.timers.tick(1000);
  }
  await rejected;
  assert.deepEqual(texts, [[{ text: 'now' }]]);
  // YouTube holds each connection open for just over 10 seconds, so this leaves no gap.
  assert.equal(connectedAt[1] - connectedAt[0], 10_000);
  assert.deepEqual(calls, ['channel?name=%40ann', 'live?uploads=UUa', 'chat?id=chat', 'chat?id=chat&pageToken=t2']);
});

test('YouTube errors: a bad key is final, an ended chat is not', async (t) => {
  const answers = [refusal(400, 'badRequest'), refusal(403, 'liveChatEnded'), refusal(429, 'tooManyRequests'), new Response('down', { status: 502 })];
  t.mock.method(globalThis, 'fetch', async () => answers.shift());
  await assert.rejects(fetchYouTubeChannel('@a'), { isFatal: true, message: 'YouTube answered HTTP 400 badRequest' });
  await assert.rejects(fetchYouTubeChannel('@a'), { isFatal: false }, 'ended');
  await assert.rejects(fetchYouTubeChannel('@a'), { isFatal: false }, 'over the limit');
  await assert.rejects(fetchYouTubeChannel('@a'), { isFatal: false, message: 'YouTube answered HTTP 502' });
});

test('only Twitch itself can ask for a reconnect, not a chatter', () => {
  assert.ok(isReconnect(':tmi.twitch.tv RECONNECT'));
  assert.ok(!isReconnect(':foo!foo@foo.tmi.twitch.tv PRIVMSG #chan :please RECONNECT'));
});

/** Lets pending promises finish, then moves the mocked clock on, until `isDone`. */
async function advanceUntil(isDone: () => boolean, tick: () => void) {
  for (let step = 0; step < 50 && !isDone(); step++) {
    await new Promise((resolve) => setImmediate(resolve));
    tick();
  }
  assert.ok(isDone());
}

test('Kick: a failed lookup is tried again, a missing channel is not', async (t) => {
  t.mock.timers.enable({ apis: ['setTimeout'] });
  const opened: string[] = [];
  const realWebSocket = globalThis.WebSocket;
  t.after(() => (globalThis.WebSocket = realWebSocket));
  globalThis.WebSocket = class { constructor(url: string) { opened.push(url); } } as unknown as typeof WebSocket;
  const answers = [
    () => { throw new TypeError('offline'); },
    () => new Response('', { status: 503 }),
    () => Response.json({ chatroom: { id: 1 } }),
    () => new Response('', { status: 404 }),
  ];
  t.mock.method(globalThis, 'fetch', async () => answers.shift()!());

  const connected = connectKick('a', () => {}, () => {}, new AbortController().signal);
  connected.catch(() => {});
  await advanceUntil(() => opened.length === 1, () => t.mock.timers.tick(5000));
  await connected;
  await assert.rejects(connectKick('nobody', () => {}, () => {}, new AbortController().signal), /404/);
});

test('YouTube: a used-up search limit does not stop the wait for a stream', async (t) => {
  t.mock.timers.enable({ apis: ['setTimeout', 'Date'] });
  const calls: string[] = [];
  t.mock.method(globalThis, 'fetch', async (address: string) => {
    const [path] = youtubeCall(address).split('?');
    calls.push(path);
    if (path === 'channel') return Response.json({ id: 'UCa', uploads: 'UUa' });
    if (path === 'search') return refusal(403, 'quotaExceeded');
    // The second look ends the wait, which would otherwise outlive the test.
    return calls.includes('search') ? refusal(400, 'badRequest') : Response.json(null);
  });
  let failure: Error | undefined;
  connectYouTube('@ann', () => {}, new AbortController().signal).catch((error) => (failure = error));
  await advanceUntil(() => failure !== undefined, () => t.mock.timers.tick(120_000));
  assert.match(failure!.message, /badRequest/);
  assert.deepEqual(calls, ['channel', 'live', 'search', 'live']);
});

test('stopping disconnects every channel, for good', async (t) => {
  t.mock.timers.enable({ apis: ['setTimeout', 'Date'] });
  const sockets: any[] = [];
  const realWebSocket = globalThis.WebSocket;
  t.after(() => (globalThis.WebSocket = realWebSocket));
  globalThis.WebSocket = class {
    isClosed = false;
    onclose = () => {};
    constructor() { sockets.push(this); }
    close() { this.isClosed = true; this.onclose(); }
  } as unknown as typeof WebSocket;
  let requests = 0;
  t.mock.method(globalThis, 'fetch', async (address: string) => {
    requests++;
    if (address.includes('kick.com')) return Response.json({ chatroom: { id: 1 } });
    return Response.json(address.includes('/channel?') ? { id: 'UCa', uploads: 'UUa' } : null);
  });
  const letRun = async (steps: number) => {
    for (let step = 0; step < steps; step++) {
      await new Promise((resolve) => setImmediate(resolve));
      t.mock.timers.tick(60_000);
    }
  };

  const stop = new AbortController();
  const received: string[] = [];
  const line = ':foo!foo@foo.tmi.twitch.tv PRIVMSG #a :hi';
  const channels = { twitch: ['a'], youtube: ['UCa'], kick: ['b'] };
  connectChannels(channels, { receive: (_, channel) => received.push(channel), report: assert.fail, signal: stop.signal });
  sockets[0].onmessage({ data: line });
  await advanceUntil(() => sockets.length === 2, () => {});
  sockets[0].close();
  await letRun(1);
  assert.equal(sockets.length, 3, 'a dropped socket reopens');

  stop.abort();
  sockets[2].onmessage({ data: line });
  await letRun(5);
  const requestsAfterStop = requests;
  await letRun(10);
  assert.deepEqual(received, ['a']);
  assert.ok(sockets.every((socket) => socket.isClosed));
  assert.deepEqual([sockets.length, requests], [3, requestsAfterStop]);
});
