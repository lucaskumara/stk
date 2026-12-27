import { safeColor, type Badge, type ChatEvent, type Part } from './messages.ts';

// Twitch chat is IRC over a websocket, readable without signing in.

export const TWITCH_SOCKET_URL = 'wss://irc-ws.chat.twitch.tv:443';

export function joinTwitch(socket: WebSocket, channel: string): void {
  socket.send('CAP REQ :twitch.tv/tags twitch.tv/commands');
  // A "justinfan" nick reads chat anonymously.
  socket.send(`NICK justinfan${Math.floor(Math.random() * 100000)}`);
  socket.send(`JOIN #${channel}`);
}

interface Line {
  tags: Map<string, string>;
  nick: string;
  command: string;
  trailing: string;
}

function parseLine(line: string): Line | null {
  const match = /^(?:@(\S+) )?(?::([^\s!]+)\S* )?([A-Z0-9]+)(?: [^:]\S*)*(?: :(.*))?$/.exec(line);
  if (!match) return null;
  const [, tags = '', nick = '', command, trailing = ''] = match;
  const pairs = tags.split(';').map((tag): [string, string] => {
    const [key, value = ''] = tag.split('=');
    return [key, value];
  });
  return { tags: new Map(pairs), nick, command, trailing };
}

const emoteUrl = (id: string) => `https://static-cdn.jtvnw.net/emoticons/v2/${id}/default/dark/2.0`;

/** The emotes tag is `id:start-end,start-end/id:start-end`, counted in code points. */
function splitEmotes(text: string, tag: string): Part[] {
  const spans = tag
    .split('/')
    .filter(Boolean)
    .flatMap((emote) => {
      const [id, ranges = ''] = emote.split(':');
      if (!/^\w+$/.test(id)) return [];
      return ranges.split(',').map((range) => {
        const [start, end] = range.split('-').map(Number);
        return { id, start, end };
      });
    })
    .sort((a, b) => a.start - b.start);

  const characters = Array.from(text);
  const parts: Part[] = [];
  let position = 0;
  for (const { id, start, end } of spans) {
    if (start > position) parts.push({ text: characters.slice(position, start).join('') });
    parts.push({ emote: characters.slice(start, end + 1).join(''), url: emoteUrl(id) });
    position = end + 1;
  }
  if (position < characters.length) parts.push({ text: characters.slice(position).join('') });
  return parts;
}

// Images for the badges that look the same everywhere. A channel's own subscriber and bits art is
// only listed by Twitch's API, which needs a registered app and a token.
const BADGE_IDS: Record<string, string> = {
  broadcaster: '5527c58c-fb7d-422d-b71b-f309dcb85cc1',
  moderator: '3267646d-33f0-4b17-b3df-f923a41db1d0',
  vip: 'b817aba4-fad8-49e2-b88a-7cc744dfa6ec',
  partner: 'd12a2e27-16f6-41d0-ab77-b780518f00a3',
  subscriber: '5d9f2208-5dd8-11e7-8513-2ff4adfae661',
  founder: '511b78a9-ab37-472f-9569-457753bbe7d3',
  premium: 'bbbe0db0-a598-423e-86d0-f9fb98ca1933',
  turbo: 'bd444ec6-8f34-4bf9-91f4-af1e3428d80f',
  staff: 'd97c37bd-a6f5-4c38-8f57-4e4bef88af34',
};

/** `name` must be one of BADGE_IDS. */
export const twitchBadge = (name: string): Badge => ({
  label: name,
  url: `https://static-cdn.jtvnw.net/badges/v1/${BADGE_IDS[name]}/2`,
});

/** The badges tag is `name/version,name/version`. */
function toBadges(tag: string): Badge[] {
  return tag.split(',').flatMap((badge) => {
    const [name] = badge.split('/');
    return Object.hasOwn(BADGE_IDS, name) ? [twitchBadge(name)] : [];
  });
}

function toMessage({ tags, nick, trailing }: Line): ChatEvent {
  // "/me waves" arrives wrapped in a CTCP ACTION.
  const text = trailing.replace(/^\x01ACTION (.*)\x01$/, '$1');
  return {
    type: 'message',
    message: {
      platform: 'twitch',
      id: tags.get('id') ?? '',
      user: nick,
      name: tags.get('display-name') || nick,
      color: safeColor(tags.get('color')),
      badges: toBadges(tags.get('badges') ?? ''),
      parts: splitEmotes(text, tags.get('emotes') ?? ''),
    },
  };
}

/** Twitch asks for this before it restarts a server. */
export const isReconnect = (line: string) => parseLine(line)?.command === 'RECONNECT';

export function parseTwitch(line: string): ChatEvent | null {
  const parsed = parseLine(line);
  if (!parsed) return null;
  switch (parsed.command) {
    case 'PRIVMSG':
      return toMessage(parsed);
    case 'CLEARMSG':
      return { type: 'deleteMessage', platform: 'twitch', id: parsed.tags.get('target-msg-id') ?? '' };
    case 'CLEARCHAT':
      return parsed.trailing
        ? { type: 'deleteUser', platform: 'twitch', user: parsed.trailing }
        : { type: 'clear', platform: 'twitch' };
    default:
      return null;
  }
}
