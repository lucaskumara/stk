// The site's only server code. Cloudflare serves the pages itself and runs this for everything else.

import { Refusal, fetchChannel, findLiveChat, openChat, searchLiveChat } from './youtube.ts';

export interface Env {
  YOUTUBE_API_KEY: string;
  /** Slows down anyone trying to use up the shared YouTube quota. */
  VISITOR_LIMIT: { limit(options: { key: string; delta: number }): Promise<{ success: boolean }> };
}

interface Route {
  /** The query parameter it can't do without. */
  needs: string;
  /** Roughly the YouTube quota it spends, counted against the visitor's limit. */
  cost: number;
  answer: (value: string, query: URLSearchParams, key: string) => Promise<Response>;
}

// Chat should be neither stored nor held back to be compressed.
const HEADERS = { 'content-type': 'application/json', 'cache-control': 'no-store, no-transform' };

const json = (body: unknown, status = 200) => new Response(JSON.stringify(body), { status, headers: HEADERS });
const refuse = (status: number, reason: string) => json({ reason }, status);

const ROUTES = new Map<string, Route>([
  ['/api/youtube/channel', { needs: 'name', cost: 1, answer: async (name, _, key) => json(await fetchChannel(name, key)) }],
  ['/api/youtube/live', { needs: 'uploads', cost: 2, answer: async (uploads, _, key) => json(await findLiveChat(uploads, key)) }],
  // Costs more than its quota, because YouTube allows only 100 searches a day.
  ['/api/youtube/search', { needs: 'channel', cost: 20, answer: async (channel, _, key) => json(await searchLiveChat(channel, key)) }],
  [
    '/api/youtube/chat',
    {
      needs: 'id',
      cost: 5,
      answer: async (id, query, key) => new Response((await openChat(id, query.get('pageToken') ?? '', key)).body, { headers: HEADERS }),
    },
  ],
]);

async function answer(request: Request, env: Env): Promise<Response> {
  const { pathname, searchParams } = new URL(request.url);
  const route = ROUTES.get(pathname);
  if (!route) return refuse(404, 'notFound');
  if (request.method !== 'GET') return refuse(405, 'methodNotAllowed');
  // Browsers set this themselves, so other sites can't have their visitors spend the quota.
  if (request.headers.get('sec-fetch-site') !== 'same-origin') return refuse(403, 'otherSite');
  const value = searchParams.get(route.needs);
  if (!value) return refuse(400, 'missingParameter');
  const visitor = request.headers.get('cf-connecting-ip') ?? '';
  const { success } = await env.VISITOR_LIMIT.limit({ key: visitor, delta: route.cost });
  if (!success) return refuse(429, 'tooManyRequests');
  return route.answer(value, searchParams, env.YOUTUBE_API_KEY);
}

export default {
  async fetch(request: Request, env: Env): Promise<Response> {
    try {
      return await answer(request, env);
    } catch (error) {
      if (error instanceof Refusal) return refuse(error.status, error.reason);
      // Not passed on: what went wrong is between this server and YouTube.
      return refuse(502, 'unreachable');
    }
  },
};
