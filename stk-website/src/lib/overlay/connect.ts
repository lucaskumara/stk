import type { ChatEvent, Platform } from './messages.ts';
import { TWITCH_SOCKET_URL, isReconnect, joinTwitch, parseTwitch } from './twitch.ts';
import { KICK_SOCKET_URL, kickChannelUrl, kickSubscribe, parseKick, type SubscriberBadge } from './kick.ts';
import {
  YouTubeError,
  fetchYouTubeChannel,
  findLiveChat,
  parseYouTube,
  searchLiveChat,
  streamChat,
  type YouTubeChannel,
} from './youtube.ts';

type Emit = (event: ChatEvent) => void;

const RETRY_MS = 5000;

const wait = (ms: number) => new Promise((resolve) => setTimeout(resolve, ms));

interface Feed {
  url: string;
  onOpen: (socket: WebSocket) => void;
  onData: (data: string, socket: WebSocket) => void;
}

// A stream runs for hours, so a dropped socket is reopened until `signal` says to stop.
function keepOpen(feed: Feed, signal: AbortSignal): void {
  if (signal.aborted) return;
  const socket = new WebSocket(feed.url);
  const close = () => socket.close();
  signal.addEventListener('abort', close);
  socket.onopen = () => feed.onOpen(socket);
  socket.onmessage = ({ data }) => feed.onData(String(data), socket);
  socket.onclose = () => {
    signal.removeEventListener('abort', close);
    setTimeout(() => keepOpen(feed, signal), RETRY_MS);
  };
}

function connectTwitch(channel: string, emit: Emit, signal: AbortSignal): void {
  const feed: Feed = {
    url: TWITCH_SOCKET_URL,
    onOpen: (socket) => joinTwitch(socket, channel),
    onData: (data, socket) => {
      for (const line of data.split('\r\n')) {
        if (line.startsWith('PING')) socket.send(line.replace('PING', 'PONG'));
        else if (isReconnect(line)) socket.close();
        else {
          const event = parseTwitch(line);
          if (event) emit(event);
        }
      }
    },
  };
  keepOpen(feed, signal);
}

/** Keeps asking while Kick or the network is down, as OBS may open the overlay before either is up. */
async function askKick(channel: string, signal: AbortSignal): Promise<Response> {
  for (;;) {
    const response = await fetch(kickChannelUrl(channel)).catch(() => null);
    if (response && response.status < 500) return response;
    await wait(RETRY_MS);
    signal.throwIfAborted();
  }
}

interface KickChannel {
  chatroomId: number;
  subscriberBadges: SubscriberBadge[];
}

async function fetchKickChannel(channel: string, signal: AbortSignal): Promise<KickChannel> {
  const response = await askKick(channel, signal);
  if (!response.ok) throw new Error(`HTTP ${response.status}`);
  const body = await response.json();
  const chatroomId = body?.chatroom?.id;
  if (typeof chatroomId !== 'number') throw new Error('no chatroom');
  return { chatroomId, subscriberBadges: body.subscriber_badges ?? [] };
}

export async function connectKick(channel: string, emit: Emit, fail: (reason: string) => void, signal: AbortSignal): Promise<void> {
  const { chatroomId, subscriberBadges } = await fetchKickChannel(channel, signal);
  const feed: Feed = {
    url: KICK_SOCKET_URL,
    onOpen: (socket) => socket.send(kickSubscribe(chatroomId)),
    onData: (data, socket) => {
      if (data.includes('"pusher:ping"')) return socket.send(JSON.stringify({ event: 'pusher:pong', data: {} }));
      // Sent when Pusher refuses the app key.
      if (data.includes('"pusher:error"')) fail('Kick refused the connection');
      const event = parseKick(data, subscriberBadges);
      if (event) emit(event);
    },
  };
  keepOpen(feed, signal);
}

// Every overlay shares 10,000 units a day. A look costs 2 and a connection 5, so the whole site gets
// under 6 hours of chat a day. YouTube holds a connection open for just over 10 seconds, so this pace
// leaves no gap between them; it only slows things down when connections close early.
const YOUTUBE_LOOK_AGAIN_MS = 120_000;
const YOUTUBE_CONNECT_EVERY_MS = 10_000;

/** Follows one stream's chat until YouTube says it is over, which arrives as a YouTubeError. */
async function followYouTubeChat(liveChatId: string, emit: Emit, signal: AbortSignal): Promise<void> {
  let pageToken = '';
  while (!signal.aborted) {
    const connectedAt = Date.now();
    try {
      for await (const page of streamChat(liveChatId, pageToken)) {
        // The first page is what was said before the overlay opened.
        const events = pageToken ? (page.items ?? []).map(parseYouTube) : [];
        for (const event of events) if (event) emit(event);
        pageToken = page.nextPageToken ?? pageToken;
        if (page.offlineAt) return;
      }
    } catch (error) {
      // A dropped connection picks up again from the last page.
      if (error instanceof YouTubeError) throw error;
    }
    await wait(Math.max(0, connectedAt + YOUTUBE_CONNECT_EVERY_MS - Date.now()));
  }
}

/** The search has a small daily limit of its own, so being refused only means nothing was found. */
async function trySearch(channel: YouTubeChannel): Promise<string | null> {
  try {
    return await searchLiveChat(channel);
  } catch (error) {
    if (error instanceof YouTubeError) return null;
    throw error;
  }
}

/** Waits for the channel to go live, follows its chat, then waits for the next stream. Rejects if it can't go on. */
export async function connectYouTube(channel: string, emit: Emit, signal: AbortSignal): Promise<void> {
  let found: YouTubeChannel | null = null;
  let hasSearched = false;
  while (!signal.aborted) {
    try {
      found ??= await fetchYouTubeChannel(channel);
      if (!found) throw new YouTubeError(404, 'channelNotFound', 'no such channel');
      let liveChatId = await findLiveChat(found);
      if (!liveChatId && !hasSearched) {
        liveChatId = await trySearch(found);
        hasSearched = true;
      }
      if (liveChatId) await followYouTubeChat(liveChatId, emit, signal);
    } catch (error) {
      if (error instanceof YouTubeError && error.isFatal) throw error;
    }
    await wait(YOUTUBE_LOOK_AGAIN_MS);
  }
}

interface Listener {
  receive: (event: ChatEvent, channel: string) => void;
  /** Told, in words for the streamer, when a channel's chat can't be read. */
  report: (problem: string) => void;
  /** Aborting it disconnects every channel. */
  signal: AbortSignal;
}

export function connectChannels(channels: Record<Platform, string[]>, { receive, report, signal }: Listener): void {
  // What was already on its way when the signal aborted is dropped here.
  const emitFrom = (channel: string) => (event: ChatEvent) => {
    if (!signal.aborted) receive(event, channel);
  };
  const reportUnlessStopped = (problem: string) => {
    if (!signal.aborted) report(problem);
  };

  for (const channel of channels.twitch) connectTwitch(channel, emitFrom(channel), signal);
  for (const channel of channels.youtube) {
    connectYouTube(channel, emitFrom(channel), signal).catch((error: Error) =>
      reportUnlessStopped(`YouTube chat for ${channel} stopped: ${error.message}`),
    );
  }
  for (const channel of channels.kick) {
    const fail = (reason: string) =>
      reportUnlessStopped(`Couldn't load Kick chat for ${channel} (${reason}). Check the name, then refresh.`);
    connectKick(channel, emitFrom(channel), fail, signal).catch((error: Error) => fail(error.message));
  }
}
