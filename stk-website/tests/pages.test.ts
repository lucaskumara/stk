// Renders the real pages to HTML, through Vite because Node can't load .svelte files itself.
import { after, before, test } from 'node:test';
import assert from 'node:assert/strict';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import { createServer, type ViteDevServer } from 'vite';

let vite: ViteDevServer;

before(async () => {
  const releases = {
    name: 'no-releases',
    resolveId: (id: string) => (id === 'virtual:releases' ? '\0releases' : null),
    load: (id: string) => (id === '\0releases' ? 'export const releases = []' : null),
  };
  vite = await createServer({
    configFile: false,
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
