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

// The plugin loads the dock from disk (file://), where Chromium won't fetch separate script files,
// so the build inlines everything into one index.html.
export default defineConfig({
  plugins: [svelte(), contentSecurityPolicy(), viteSingleFile()],
  build: {
    outDir: '../data/dock',
    emptyOutDir: true,
    // OBS 31+ embeds Chromium 127 or newer.
    target: 'chrome127',
  },
  server: { port: 5179, strictPort: true },
});
