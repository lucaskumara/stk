import { defineConfig, type Plugin } from 'vite';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import { viteSingleFile } from 'vite-plugin-singlefile';

// The shipped page may only run its own inline code: no network, no remote scripts or images.
// vite-plugin-singlefile warns that this blocks inline code; it misreads the escaped quotes in
// 'unsafe-inline'. The built page runs fine under it.
// Dev mode skips this because Vite's dev server needs to load modules and open a reload socket.
function contentSecurityPolicy(): Plugin {
  const policy = "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src data:; font-src data:";
  return {
    name: 'stk-csp',
    apply: 'build',
    transformIndexHtml: () => [
      { tag: 'meta', attrs: { 'http-equiv': 'Content-Security-Policy', content: policy }, injectTo: 'head-prepend' },
    ],
  };
}

const DOCKS = ['multistream', 'chat', 'manager'];

// The plugin loads each dock page from disk (file://), where Chromium won't fetch separate script
// files, so each page is inlined into one file. The single-file plugin takes one page per build, so
// `npm run build` builds each dock in turn (`--mode <dock>`) into data/docks/<dock>.html.
// The dev server serves all three: /multistream.html, /chat.html, /manager.html.
export default defineConfig(({ command, mode }) => {
  if (command === 'build' && !DOCKS.includes(mode))
    throw new Error(`Build one dock at a time: --mode ${DOCKS.join(' | ')}`);
  return {
    plugins: [svelte(), contentSecurityPolicy(), viteSingleFile()],
    build: {
      outDir: '../data/docks',
      // The three builds share the folder.
      emptyOutDir: false,
      rollupOptions: { input: `${mode}.html` },
      // OBS 31+ embeds Chromium 127 or newer.
      target: 'chrome127',
    },
    server: { port: 5178, strictPort: true },
  };
});
