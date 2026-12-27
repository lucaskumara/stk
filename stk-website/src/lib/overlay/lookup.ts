// Confirms a channel exists before it is added, using what each chat already answers.

import type { Platform } from './messages.ts';
import { kickChannelUrl } from './kick.ts';
import { TWITCH_SOCKET_URL, joinTwitch } from './twitch.ts';
import { fetchYouTubeChannel } from './youtube.ts';

const TWITCH_ANSWER_MS = 6000;

/** Twitch describes a room (ROOMSTATE) after joining it only if the channel exists. */
function findTwitch(channel: string): Promise<string | null> {
  return new Promise((resolve, reject) => {
    const socket = new WebSocket(TWITCH_SOCKET_URL);
    let isConnected = false;
    const settle = (finish: () => void) => {
      clearTimeout(timer);
      socket.onclose = null;
      socket.close();
      finish();
    };
    const fail = () => settle(() => reject(new Error("couldn't reach Twitch")));
    const timer = setTimeout(() => (isConnected ? settle(() => resolve(null)) : fail()), TWITCH_ANSWER_MS);
    socket.onopen = () => joinTwitch(socket, channel);
    socket.onmessage = ({ data }) => {
      const text = String(data);
      isConnected ||= text.includes(' 001 ');
      if (text.includes(` ROOMSTATE #${channel}`)) settle(() => resolve(channel));
    };
    socket.onclose = fail;
  });
}

/** Kick's addresses often spell a username's underscores as dashes, so both are tried. */
async function findKick(channel: string): Promise<string | null> {
  for (const slug of new Set([channel, channel.replaceAll('_', '-')])) {
    const response = await fetch(kickChannelUrl(slug));
    if (response.ok) return slug;
    if (response.status !== 404) throw new Error(`Kick answered HTTP ${response.status}`);
  }
  return null;
}

const findYouTube = async (channel: string) => ((await fetchYouTubeChannel(channel)) ? channel : null);

/** The channel's name as its chat knows it, or null when there is no such channel. */
export function findChannel(platform: Platform, channel: string): Promise<string | null> {
  if (platform === 'youtube') return findYouTube(channel);
  return platform === 'twitch' ? findTwitch(channel) : findKick(channel);
}
