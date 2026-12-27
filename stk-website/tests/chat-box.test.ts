// Renders the overlay's chat to HTML, through Vite because Node can't load .svelte files itself.
import { after, before, test } from 'node:test';
import assert from 'node:assert/strict';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import { createServer, type ViteDevServer } from 'vite';
import { parseConfig } from '../src/lib/overlay/config.ts';
import { parseYouTube } from '../src/lib/overlay/youtube.ts';

let vite: ViteDevServer;

before(async () => {
  vite = await createServer({
    configFile: false,
    plugins: [svelte()],
    server: { middlewareMode: true, ws: false, watch: null },
    optimizeDeps: { noDiscovery: true },
    appType: 'custom',
    logLevel: 'error',
  });
});
after(() => vite.close());

async function renderYouTubeChat(roles: object, query = ''): Promise<string> {
  const event = parseYouTube({
    id: 'm',
    snippet: { type: 'textMessageEvent', displayMessage: 'hi' },
    authorDetails: { channelId: 'UCa', displayName: '@Ann', ...roles },
  });
  assert.equal(event?.type, 'message');
  const messages = [{ ...event.message, channel: '@ann', at: Date.now() }];
  const { render } = await vite.ssrLoadModule('svelte/server');
  const { default: ChatBox } = await vite.ssrLoadModule('/src/overlays/ChatBox.svelte');
  return render(ChatBox, { props: { messages, config: parseConfig(query) } }).body;
}

test('YouTube badges reach the overlay as images', async () => {
  const chat = await renderYouTubeChat({ isChatModerator: true, isChatSponsor: true, isVerified: true }, 'badges=on');
  const badges = [...chat.matchAll(/<img class="badge[^>]*src="data:image\/svg\+xml,[^"]+"[^>]*alt="(\w+)"/g)];
  assert.deepEqual(badges.map(([, label]) => label), ['Moderator', 'Member', 'Verified']);
});

test('badges are hidden unless turned on, leaving the platform icon and the name', async () => {
  const chat = await renderYouTubeChat({ isChatModerator: true });
  assert.doesNotMatch(chat, /class="badge/);
  assert.match(chat, /class="platform/);
  assert.match(chat, />Ann</);
});

test("the owner's highlighted name has no colon after it, as on YouTube", async () => {
  const textOf = (chat: string) => chat.replace(/<!--.*?-->|<[^>]*>/g, '').replace(/\s+/g, ' ').trim();
  assert.equal(textOf(await renderYouTubeChat({ isChatOwner: true })), 'Ann hi');
  assert.equal(textOf(await renderYouTubeChat({})), 'Ann: hi');
});

test("only the YouTube channel owner's name is highlighted", async () => {
  const highlightedName = /<strong class="[^"]*highlighted[^"]*"[^>]*>Ann</;
  assert.match(await renderYouTubeChat({ isChatOwner: true }), highlightedName);
  assert.doesNotMatch(await renderYouTubeChat({ isChatModerator: true }), highlightedName);
});
