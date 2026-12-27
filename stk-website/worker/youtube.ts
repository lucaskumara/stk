// The calls to YouTube's official Data API. They need a key whose daily quota everyone using the overlay
// shares, so they run here and the browser only sees the answers.

const API = 'https://youtube.googleapis.com/youtube/v3';
// The key is locked to the site's address in Google Cloud, so calls have to name it, even in dev.
const SITE = 'https://stk.streamtoolkit.workers.dev/';

export interface YouTubeChannel {
  id: string;
  /** The playlist of everything the channel publishes, live streams included. */
  uploads: string;
}

/** YouTube refused a call. Holds only its short reason, since its full wording can name the Google project. */
export class Refusal extends Error {
  readonly status: number;
  readonly reason: string;

  constructor(status: number, reason: string) {
    super(`YouTube answered HTTP ${status} ${reason}`);
    this.status = status;
    this.reason = reason;
  }
}

async function callApi(path: string, params: Record<string, string>, key: string): Promise<Response> {
  // The key goes in a header, which stays out of logs.
  const response = await fetch(`${API}/${path}?${new URLSearchParams(params)}`, {
    headers: { 'x-goog-api-key': key, referer: SITE },
  });
  if (response.ok) return response;
  const body: any = await response.json().catch(() => null);
  throw new Refusal(response.status, body?.error?.errors?.[0]?.reason ?? '');
}

const callJson = async (path: string, params: Record<string, string>, key: string): Promise<any> =>
  (await callApi(path, params, key)).json();

/** `channel` is an "@handle" or a "UC..." id. */
export async function fetchChannel(channel: string, key: string): Promise<YouTubeChannel | null> {
  const which: Record<string, string> = channel.startsWith('@') ? { forHandle: channel } : { id: channel };
  const found = (await callJson('channels', { part: 'contentDetails', ...which }, key)).items?.[0];
  return found ? { id: found.id, uploads: found.contentDetails.relatedPlaylists.uploads } : null;
}

async function liveChatAmong(videoIds: string[], key: string): Promise<string | null> {
  if (!videoIds.length) return null;
  const { items = [] } = await callJson('videos', { part: 'liveStreamingDetails', id: videoIds.join(',') }, key);
  // Scheduled streams have a chat too, but no start time yet.
  const live = items
    .map((video: any) => video.liveStreamingDetails)
    .find((stream: any) => stream?.activeLiveChatId && stream.actualStartTime && !stream.actualEndTime);
  return live?.activeLiveChatId ?? null;
}

export async function findLiveChat(uploads: string, key: string): Promise<string | null> {
  const { items = [] } = await callJson('playlistItems', { part: 'contentDetails', playlistId: uploads, maxResults: '50' }, key);
  return liveChatAmong(items.map((item: any) => item.contentDetails.videoId), key);
}

/** Finds round-the-clock streams that newer uploads have buried. */
export async function searchLiveChat(channelId: string, key: string): Promise<string | null> {
  const { items = [] } = await callJson('search', { part: 'id', channelId, eventType: 'live', type: 'video' }, key);
  return liveChatAmong(items.map((item: any) => item.id.videoId), key);
}

/** YouTube pushes pages of chat down this response, then closes it after about 10 seconds. */
export function openChat(liveChatId: string, pageToken: string, key: string): Promise<Response> {
  const params = { part: 'id,snippet,authorDetails', liveChatId, ...(pageToken && { pageToken }) };
  return callApi('liveChat/messages/stream', params, key);
}
