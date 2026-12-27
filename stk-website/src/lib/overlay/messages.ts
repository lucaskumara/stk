export type Platform = 'twitch' | 'youtube' | 'kick';

export const PLATFORM_NAMES: Record<Platform, string> = { twitch: 'Twitch', youtube: 'YouTube', kick: 'Kick' };
export const PLATFORMS = Object.keys(PLATFORM_NAMES) as Platform[];

export type Part = { text: string } | { emote: string; url: string };

/** Drawn as its image, or as its label where the platform publishes no image. */
export interface Badge {
  label: string;
  url?: string;
}

/** A message as a chat sends it. */
export interface ParsedMessage {
  platform: Platform;
  id: string;
  /** What bans name: the lowercase login, or YouTube's channel id. */
  user: string;
  name: string;
  color: string;
  /** YouTube marks a channel's owner this way, where the others have a badge. */
  isHighlighted?: boolean;
  badges: Badge[];
  parts: Part[];
}

export interface ChatMessage extends ParsedMessage {
  channel: string;
  /** When it arrived, in epoch milliseconds. */
  at: number;
}

export type ChatEvent =
  | { type: 'message'; message: ParsedMessage }
  | { type: 'deleteMessage'; platform: Platform; id: string }
  | { type: 'deleteUser'; platform: Platform; user: string }
  | { type: 'clear'; platform: Platform };

export const MAX_MESSAGES = 50;

/** Removals only reach the channel they were made in, which `channel` names. */
export function applyEvent(messages: ChatMessage[], event: ChatEvent, channel: string, now = Date.now()): ChatMessage[] {
  if (event.type === 'message') return [...messages, { ...event.message, channel, at: now }].slice(-MAX_MESSAGES);
  return messages.filter((message) => {
    if (message.platform !== event.platform || message.channel !== channel) return true;
    if (event.type === 'deleteMessage') return message.id !== event.id;
    if (event.type === 'deleteUser') return message.user !== event.user;
    return false;
  });
}

const BOTS = new Set([
  'nightbot', 'streamelements', 'streamlabs', 'moobot', 'fossabot', 'wizebot', 'sery_bot', 'soundalerts', 'botrix', 'botrixofficial', 'kickbot',
]);

// YouTube's bots are only known by their display name.
const isBot = ({ user, name }: ChatMessage) => BOTS.has(user) || BOTS.has(name.toLowerCase());

export function visibleMessages(
  messages: ChatMessage[],
  { fadeSeconds, hideBots }: { fadeSeconds: number; hideBots: boolean },
  now: number,
): ChatMessage[] {
  return messages.filter(
    (message) => !(hideBots && isBot(message)) && !(fadeSeconds && now - message.at >= fadeSeconds * 1000),
  );
}

/** Colors come from strangers and go into a style attribute, so only plain hex passes. */
export function safeColor(color: unknown): string {
  return typeof color === 'string' && /^#[0-9a-f]{6}$/i.test(color) ? color : '';
}
