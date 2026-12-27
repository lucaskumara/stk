import { kickRoleBadge } from './kick-badges.ts';
import { safeColor, type Badge, type ChatEvent, type Part } from './messages.ts';

// Kick publishes chat over Pusher. Neither this nor the channel lookup is a documented API,
// so they can change without notice.

// shortcut: Kick's app key is hardcoded and they do rotate it (the overlay then says so). If that
// keeps happening, ask web.kick.com/api/v1/realtime/connection for the key at connect time.
export const KICK_SOCKET_URL =
  'wss://ws-us2.pusher.com/app/34bf7a0ff419a2a775b9?protocol=7&client=js&version=8.4.0&flash=false';

export const kickChannelUrl = (channel: string) => `https://kick.com/api/v2/channels/${channel}`;

export const kickSubscribe = (chatroomId: number) =>
  JSON.stringify({ event: 'pusher:subscribe', data: { auth: '', channel: `chatrooms.${chatroomId}.v2` } });

/** Emotes arrive inline as `[emote:123:name]`. */
function splitEmotes(content: string): Part[] {
  // Splitting on two captures yields text, id, name, text, id, name, ..., text.
  const pieces = content.split(/\[emote:(\d+):([^\]]*)\]/);
  const parts: Part[] = [];
  for (let i = 0; i < pieces.length; i += 3) {
    if (pieces[i]) parts.push({ text: pieces[i] });
    const id = pieces[i + 1];
    if (id) parts.push({ emote: pieces[i + 2], url: `https://files.kick.com/emotes/${id}/fullsize` });
  }
  return parts;
}

/** A channel's own subscriber art, from its `subscriber_badges`. */
export interface SubscriberBadge {
  months: number;
  badge_image: { src: string };
}

const MAX_BADGES = 4;

function toBadge(badge: any, subscriberBadges: SubscriberBadge[]): Badge {
  if (badge.image_url) return { label: String(badge.name), url: String(badge.image_url) };
  const drawn = kickRoleBadge(String(badge.type), String(badge.text));
  if (badge.type !== 'subscriber') return drawn;
  const earned = subscriberBadges.filter((art) => art.months <= (badge.count || 1));
  const best = earned.sort((a, b) => b.months - a.months)[0];
  return best ? { ...drawn, url: best.badge_image.src } : drawn;
}

/**
 * Picks and orders badges as Kick's own chat does. The roles are in `badges`, without an image; `badges_v2`
 * holds the rest, each with its own.
 */
function toBadges(identity: any, subscriberBadges: SubscriberBadge[]): Badge[] {
  const roles = (identity?.badges ?? []).filter((badge: any) => badge.active !== false);
  const others = (identity?.badges_v2 ?? []).filter((badge: any) => badge.selected !== false && badge.image_url);
  const place = (badge: any): number => badge.sort_order ?? Number.MAX_SAFE_INTEGER;
  return [...roles, ...others]
    .sort((a, b) => place(a) - place(b))
    .slice(0, MAX_BADGES)
    .map((badge) => toBadge(badge, subscriberBadges));
}

function toEvent(name: string, data: any, subscriberBadges: SubscriberBadge[]): ChatEvent | null {
  switch (name) {
    case 'App\\Events\\ChatMessageEvent':
      return {
        type: 'message',
        message: {
          platform: 'kick',
          id: String(data.id),
          user: String(data.sender.slug),
          name: String(data.sender.username),
          color: safeColor(data.sender.identity?.color),
          badges: toBadges(data.sender.identity, subscriberBadges),
          parts: splitEmotes(String(data.content)),
        },
      };
    case 'App\\Events\\MessageDeletedEvent':
      return { type: 'deleteMessage', platform: 'kick', id: String(data.message.id) };
    case 'App\\Events\\UserBannedEvent':
      return { type: 'deleteUser', platform: 'kick', user: String(data.user.slug) };
    case 'App\\Events\\ChatroomClearEvent':
      return { type: 'clear', platform: 'kick' };
    default:
      return null;
  }
}

export function parseKick(frame: string, subscriberBadges: SubscriberBadge[] = []): ChatEvent | null {
  try {
    const { event, data } = JSON.parse(frame);
    // Pusher sends the payload as a JSON string inside the JSON frame.
    return toEvent(event, typeof data === 'string' ? JSON.parse(data) : data, subscriberBadges);
  } catch {
    // A frame of an unexpected shape is skipped; the overlay keeps running.
    return null;
  }
}
