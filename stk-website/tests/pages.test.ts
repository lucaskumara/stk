// Renders the real pages to HTML, through Vite because Node can't load .svelte files itself.
import { after, before, test } from 'node:test';
import assert from 'node:assert/strict';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import { createServer, type ViteDevServer } from 'vite';

let vite: ViteDevServer;

before(async () => {
  const release = { tag: 'multistream-v1.0.0', notesUrl: 'https://example.com/notes', zip: { url: 'https://example.com/ms.zip', bytes: 2048 } };
  const releases = {
    name: 'one-release',
    resolveId: (id: string) => (id === 'virtual:releases' ? '\0releases' : null),
    load: (id: string) => (id === '\0releases' ? `export const releases = ${JSON.stringify([release])}` : null),
  };
  vite = await createServer({
    configFile: false,
    // Its own cache: test files run at once, and Vite servers sharing one break each other.
    cacheDir: 'node_modules/.vite-pages-test',
    plugins: [svelte(), releases],
    server: { middlewareMode: true, ws: false, watch: null },
    optimizeDeps: { noDiscovery: true },
    appType: 'custom',
    logLevel: 'error',
  });
});
after(() => vite.close());

async function renderPage(path: string): Promise<string> {
  const { render } = await vite.ssrLoadModule('svelte/server');
  const { default: page } = await vite.ssrLoadModule(path);
  // Svelte marks its blocks with comments, which would split the text the tests look for.
  return render(page).body.replace(/<!--.*?-->/g, '');
}

test('the tool is called Chat Overlay on the front page and its own', async () => {
  assert.match(await renderPage('/src/App.svelte'), /<h3[^>]*>Chat Overlay<\/h3>/);
  assert.match(await renderPage('/src/overlays/OverlayBuilder.svelte'), /<h1[^>]*>Chat Overlay<\/h1>/);
});

test('the speed slider sits under the Sample/Live switch, between its Slow and Fast labels', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  const places = ['>Sample</button>', '>Live</button>', '>Slow</span>', 'aria-label="Sample chat speed"', '>Fast</span>'].map((part) => page.indexOf(part));
  assert.ok(!places.includes(-1), `missing: ${places}`);
  assert.deepEqual(places, places.toSorted((a, b) => a - b));
});

test('the preview has a corner to drag', async () => {
  assert.match(await renderPage('/src/overlays/OverlayBuilder.svelte'), /title="Drag to resize"/);
});

test('the background color box stays in place, disabled, while the background is transparent', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  assert.match(page, /<input type="checkbox" checked[^>]*>\s*Transparent/);
  assert.match(page, /<input(?=[^>]*type="color")(?=[^>]*aria-label="Background color")(?=[^>]* disabled)[^>]*>/);
  assert.doesNotMatch(page, /see-through/i);
});

test('messages hide after one of a few preset times, 30 seconds to begin with', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  const group = /aria-label="Hide messages after"[^>]*>(.*?)<\/div>/s.exec(page)?.[1] ?? '';
  const buttons = [...group.matchAll(/<button[^>]*aria-pressed="(\w+)"[^>]*>(.*?)<\/button>/gs)];
  assert.deepEqual(buttons.map(([, , label]) => label), ['Never', '2s', '5s', '10s', '15s', '30s', '60s']);
  assert.deepEqual(buttons.filter(([, pressed]) => pressed === 'true').map(([, , label]) => label), ['30s']);
});

test('the hide time highlight, which slides between the buttons, starts on 30s', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  assert.match(page, /<div class="choices sliding[^"]*" style="--count: 7; --position: 5;?"/);
});

test('each platform in the channel dropdown has its icon beside its name', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  const select = /<select[^>]*aria-label="Platform"[^>]*>(.*?)<\/select>/s.exec(page)?.[1] ?? '';
  const options = [...select.matchAll(/<option[^>]*>(.*?)<\/option>/gs)].map(([, content]) => content);
  assert.deepEqual(options.map((content) => content.replace(/<[^>]*>/g, '').trim()), ['Twitch', 'YouTube', 'Kick']);
  for (const content of options) assert.match(content, /<svg.*<\/svg>/s);
});

test('the direction is offered as where new messages appear, the bottom to begin with', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  const select = /<label[^>]*>\s*New messages\s*<select[^>]*>(.*?)<\/select>/s.exec(page)?.[1] ?? '';
  assert.match(select, /<option value="up"[^>]* selected[^>]*>Bottom<\/option>/);
  assert.match(select, /<option value="down"[^>]*>Top<\/option>/);
});

test('the overlay link sits above the preview, and the options follow it', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  const places = ['aria-label="Overlay link"', '>Copy link</button>', 'title="Drag to resize"', 'Size in OBS: 400 × 600', '>Channels</h2>', '>Reset settings</button>'].map((part) => page.indexOf(part));
  assert.ok(!places.includes(-1), `missing: ${places}`);
  assert.deepEqual(places, places.toSorted((a, b) => a - b));
});

test('the page says what to do with the link', async () => {
  assert.match(await renderPage('/src/overlays/OverlayBuilder.svelte'), /add the link to OBS as a Browser source/);
});

test('the size fields show their limits', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  assert.match(page, /Width\s*<input[^>]*>\s*<span[^>]*>200 to 1920<\/span>/);
  assert.match(page, /Height\s*<input[^>]*>\s*<span[^>]*>100 to 1080<\/span>/);
});

test('Undo is offered only after a reset', async () => {
  const page = await renderPage('/src/overlays/OverlayBuilder.svelte');
  assert.match(page, /Keeps your channels\./);
  assert.doesNotMatch(page, />Undo</);
});

test('a download says what it needs', async () => {
  assert.match(await renderPage('/src/App.svelte'), /Download\s*<\/a>\s*<span[^>]*>Windows, OBS 32 or later<\/span>/);
});
