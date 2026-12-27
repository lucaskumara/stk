// An overlay's whole setup lives in its link's query string, so the site needs no backend.

import { PLATFORMS, type Platform } from './messages.ts';

export const FONTS = {
  instrument: { label: 'Instrument Sans', family: "'Instrument Sans', sans-serif" },
  mono: { label: 'JetBrains Mono', family: "'JetBrains Mono', monospace" },
  arial: { label: 'Arial', family: 'Arial, sans-serif' },
  verdana: { label: 'Verdana', family: 'Verdana, sans-serif' },
  trebuchet: { label: 'Trebuchet', family: "'Trebuchet MS', sans-serif" },
  georgia: { label: 'Georgia', family: 'Georgia, serif' },
  comic: { label: 'Comic Sans', family: "'Comic Sans MS', cursive" },
};

export interface OverlayConfig {
  channels: Record<Platform, string[]>;
  width: number;
  height: number;
  fontSize: number;
  font: keyof typeof FONTS;
  /** Which way messages travel: 'up' puts the newest at the bottom. */
  direction: 'up' | 'down';
  /** '#rrggbb', or '' for transparent. */
  background: string;
  /** Seconds a message stays on screen; 0 keeps it. */
  fadeSeconds: number;
  hideBots: boolean;
  showIcons: boolean;
  showBadges: boolean;
  showTime: boolean;
}

export const WIDTH = { min: 200, max: 1920, fallback: 400 };
export const HEIGHT = { min: 100, max: 1080, fallback: 600 };
export const FONT_SIZE = { min: 14, max: 36, step: 2, fallback: 22 };
/** Wider than the presets, so links made before them keep their times. */
const FADE_SECONDS = { min: 0, max: 120, fallback: 30 };
export const FADE_PRESETS = [0, 2, 5, 10, 15, 30, 60];

// The same rules as stk-chat's Channels::normalise.
const CHANNEL: Record<Exclude<Platform, 'youtube'>, { host: RegExp; name: RegExp }> = {
  twitch: { host: /^twitch\.tv\//i, name: /^[a-z0-9_]{3,25}$/ },
  kick: { host: /^kick\.com\//i, name: /^[a-z0-9_-]{3,25}$/ },
};

const withoutSite = (input: string) => input.trim().replace(/^(https?:\/\/)?(www\.|m\.)?/i, '');

/** Returns an "@handle" or a "UC..." id. Ids keep their capitals, which matter. */
function normaliseYouTube(input: string): string {
  const path = withoutSite(input).replace(/^youtube\.com\//i, '');
  const id = /^(?:channel\/)?(UC[\w-]{22})(?:[/?]|$)/.exec(path);
  if (id) return id[1];
  // Without its "@", only a bare name counts: a path is some other kind of link.
  const handle = /^@([\w.-]{3,30})(?:[/?]|$)/.exec(path) ?? /^([\w.-]{3,30})$/.exec(path);
  return handle ? `@${handle[1].toLowerCase()}` : '';
}

/** Takes a channel name or a link to it. Returns '' when it is neither. */
export function normaliseChannel(platform: Platform, input: string): string {
  if (platform === 'youtube') return normaliseYouTube(input);
  const { host, name } = CHANNEL[platform];
  const channel = withoutSite(input).replace(host, '').split(/[/?]/)[0].toLowerCase();
  return name.test(channel) ? channel : '';
}

function clamp(value: string | null, range: { min: number; max: number; fallback: number }): number {
  const number = value ? Number(value) : NaN;
  if (!Number.isFinite(number)) return range.fallback;
  return Math.min(range.max, Math.max(range.min, Math.round(number)));
}

/** The overlay's size after its centered preview, drawn at `scale`, has had its bottom right corner dragged. */
export function draggedSize(start: { width: number; height: number }, moved: { x: number; y: number }, scale: number) {
  return {
    width: clamp(String(start.width + (2 * moved.x) / scale), WIDTH),
    height: clamp(String(start.height + moved.y / scale), HEIGHT),
  };
}

function channelList(platform: Platform, value: string | null): string[] {
  const channels = (value ?? '').split(',').map((input) => normaliseChannel(platform, input));
  return [...new Set(channels.filter(Boolean))];
}

export function parseConfig(query: string): OverlayConfig {
  const params = new URLSearchParams(query);
  const font = params.get('font') ?? '';
  const background = params.get('bg') ?? '';
  return {
    channels: {
      twitch: channelList('twitch', params.get('twitch')),
      youtube: channelList('youtube', params.get('youtube')),
      kick: channelList('kick', params.get('kick')),
    },
    width: clamp(params.get('w'), WIDTH),
    height: clamp(params.get('h'), HEIGHT),
    fontSize: clamp(params.get('size'), FONT_SIZE),
    font: Object.hasOwn(FONTS, font) ? (font as OverlayConfig['font']) : 'instrument',
    direction: params.get('dir') === 'down' ? 'down' : 'up',
    background: /^#[0-9a-f]{6}$/i.test(background) ? background : '',
    fadeSeconds: clamp(params.get('fade'), FADE_SECONDS),
    hideBots: params.get('bots') === 'hide',
    showIcons: params.get('icons') !== 'off',
    showBadges: params.get('badges') === 'on',
    showTime: params.get('time') === 'on',
  };
}

/** Every setting back to its default, with the channels kept. */
export function resetSettings({ channels }: OverlayConfig): OverlayConfig {
  return { ...parseConfig(''), channels };
}

export function hasDefaultSettings(config: OverlayConfig): boolean {
  return toQuery(config) === toQuery(resetSettings(config));
}

/** Undoes a reset, keeping any channels added or removed since. */
export function restoreSettings(beforeReset: OverlayConfig, { channels }: OverlayConfig): OverlayConfig {
  return { ...beforeReset, channels };
}

export function toQuery(config: OverlayConfig): string {
  const params = new URLSearchParams();
  for (const platform of PLATFORMS) {
    if (config.channels[platform].length) params.set(platform, config.channels[platform].join(','));
  }
  params.set('w', String(config.width));
  params.set('h', String(config.height));
  params.set('size', String(config.fontSize));
  params.set('font', config.font);
  params.set('dir', config.direction);
  if (config.background) params.set('bg', config.background);
  params.set('fade', String(config.fadeSeconds));
  if (config.hideBots) params.set('bots', 'hide');
  if (!config.showIcons) params.set('icons', 'off');
  if (config.showBadges) params.set('badges', 'on');
  if (config.showTime) params.set('time', 'on');
  return params.toString();
}
