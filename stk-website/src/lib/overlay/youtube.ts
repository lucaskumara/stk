import type { Badge, ChatEvent } from './messages.ts';
import { MEMBER, MODERATOR, VERIFIED } from './youtube-badges.ts';

// YouTube chat comes from its official Data API, the only way it lets another site read it. The API needs
// a key, so the calls go through the site's own server (worker/), which adds it.

const API = '/api/youtube';

// Trying again later can work after these. A channel with no uploads yet has no playlist.
const PASSING_REASONS = new Set(['liveChatEnded', 'liveChatDisabled', 'liveChatNotFound', 'playlistNotFound', 'rateLimitExceeded']);

export class YouTubeError extends Error {
  /** Trying again soon won't help, such as a bad key or a spent quota. */
  readonly isFatal: boolean;

  constructor(status: number, reason: string, message: string) {
    super(message);
    this.isFatal = status >= 400 && status < 500 && status !== 429 && !PASSING_REASONS.has(reason);
  }
}

async function toError(response: Response): Promise<YouTubeError> {
  const { reason = '' } = await response.json().catch(() => ({}));
  const message =
    reason === 'quotaExceeded'
      ? "STK's YouTube limit for today is used up"
      : `YouTube answered HTTP ${response.status}${reason && ` ${reason}`}`;
  return new YouTubeError(response.status, reason, message);
}

async function askServer(path: string, params: Record<string, string>): Promise<Response> {
  const response = await fetch(`${API}/${path}?${new URLSearchParams(params)}`);
  if (!response.ok) throw await toError(response);
  return response;
}

export interface YouTubeChannel {
  id: string;
  /** The playlist of everything the channel publishes, live streams included. */
  uploads: string;
}

/** `channel` is an "@handle" or a "UC..." id. */
export const fetchYouTubeChannel = async (channel: string): Promise<YouTubeChannel | null> =>
  (await askServer('channel', { name: channel })).json();

/** The live stream's chat id, if there is one. Costs 2 quota units, so it can be repeated while waiting. */
export const findLiveChat = async ({ uploads }: YouTubeChannel): Promise<string | null> =>
  (await askServer('live', { uploads })).json();

/** Finds round-the-clock streams that newer uploads have buried. Only 100 searches a day are allowed. */
export const searchLiveChat = async ({ id }: YouTubeChannel): Promise<string | null> =>
  (await askServer('search', { channel: id })).json();

/** Takes the complete top-level objects off the front of a JSON array that is still arriving. */
export function splitObjects(text: string): { objects: any[]; rest: string } {
  const objects: any[] = [];
  let depth = 0;
  let start = 0;
  let end = 0;
  let isInString = false;
  for (let i = 0; i < text.length; i++) {
    const character = text[i];
    if (isInString) {
      if (character === '\\') i++;
      else if (character === '"') isInString = false;
    } else if (character === '"') isInString = true;
    else if (character === '{' && depth++ === 0) start = i;
    else if (character === '}' && --depth === 0) {
      end = i + 1;
      objects.push(JSON.parse(text.slice(start, end)));
    }
  }
  return { objects, rest: text.slice(end) };
}

interface ChatPage {
  items?: any[];
  nextPageToken?: string;
  offlineAt?: string;
}

/** One streaming connection. YouTube pushes pages down it, then closes it after about 10 seconds. */
export async function* streamChat(liveChatId: string, pageToken: string): AsyncGenerator<ChatPage> {
  const response = await askServer('chat', { id: liveChatId, ...(pageToken && { pageToken }) });
  const reader = response.body!.pipeThrough(new TextDecoderStream()).getReader();
  let pending = '';
  for (;;) {
    const { done, value } = await reader.read();
    if (done) return;
    const { objects, rest } = splitObjects(pending + value);
    pending = rest;
    yield* objects;
  }
}

function toBadges(author: any): Badge[] {
  const roles: [boolean, Badge][] = [
    [author.isChatModerator, MODERATOR],
    [author.isChatSponsor, MEMBER],
    [author.isVerified, VERIFIED],
  ];
  return roles.filter(([hasRole]) => hasRole).map(([, badge]) => badge);
}

export function parseYouTube({ id, snippet, authorDetails }: any): ChatEvent | null {
  switch (snippet?.type) {
    case 'textMessageEvent':
    case 'superChatEvent':
      return {
        type: 'message',
        message: {
          platform: 'youtube',
          id: String(id),
          user: String(authorDetails.channelId),
          name: String(authorDetails.displayName).replace(/^@/, ''),
          color: '',
          isHighlighted: Boolean(authorDetails.isChatOwner),
          badges: toBadges(authorDetails),
          parts: [{ text: String(snippet.displayMessage ?? '') }],
        },
      };
    case 'tombstone':
      return { type: 'deleteMessage', platform: 'youtube', id: String(id) };
    case 'userBannedEvent':
      return { type: 'deleteUser', platform: 'youtube', user: String(snippet.userBannedDetails?.bannedUserDetails?.channelId) };
    default:
      return null;
  }
}
