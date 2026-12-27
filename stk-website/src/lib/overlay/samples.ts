import { kickRoleBadge } from './kick-badges.ts';
import { twitchBadge } from './twitch.ts';
import { MEMBER } from './youtube-badges.ts';
import type { Badge, ParsedMessage, Platform } from './messages.ts';

const MOD = twitchBadge('moderator');
const VIP = twitchBadge('vip');
const SUB = twitchBadge('subscriber');

// Made-up chatters for the builder's preview.
const CHATTERS: [name: string, platform: Platform, color: string, badges?: Badge[]][] = [
  ['PixelFox', 'twitch', '#ff7f50', [MOD, SUB]],
  ['mossy', 'kick', '#53fc18', [kickRoleBadge('moderator', 'Moderator')]],
  ['NightOwl_92', 'twitch', '#4da6ff', [VIP]],
  ['tofu', 'kick', '#ffd166'],
  ['RubberDuck', 'twitch', '#e879f9'],
  ['sleepyjay', 'kick', '#ff6b6b'],
  ['Juniper', 'youtube', '', [MEMBER]],
  ['marcoplays', 'youtube', ''],
  ['CrateDigger', 'twitch', '#2dd4bf', [SUB]],
  ['Nightbot', 'twitch', '#8b8b8b', [MOD]],
];

const LINES = [
  'hello chat!',
  'this overlay looks clean',
  'LOL',
  'no way',
  'W stream',
  'how long have you been live?',
  'gg',
  "first time here, what's the game?",
  'that was actually insane, please clip it before everyone forgets',
  'brb getting snacks',
  '????',
  "let's gooo",
];

const pick = <T>(list: T[], random: () => number) => list[Math.floor(random() * list.length)];

export function sampleMessage(id: number, random: () => number = Math.random): ParsedMessage {
  const [name, platform, color, badges = []] = pick(CHATTERS, random);
  return { platform, id: String(id), user: name.toLowerCase(), name, color, badges, parts: [{ text: pick(LINES, random) }] };
}

/** The preview's speeds, as the range of gaps between messages. */
export const CHAT_SPEEDS = [
  { label: 'Slow', minMs: 5000, maxMs: 10000 },
  { label: 'Medium', minMs: 2000, maxMs: 5000 },
  { label: 'Fast', minMs: 200, maxMs: 2000 },
];

export const sampleDelayMs = ({ minMs, maxMs }: (typeof CHAT_SPEEDS)[number], random: () => number = Math.random) =>
  Math.round(minMs + random() * (maxMs - minMs));
