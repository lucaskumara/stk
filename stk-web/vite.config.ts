import { defineConfig } from 'vite';
import { svelte } from '@sveltejs/vite-plugin-svelte';

// A plain static site: `npm run build` writes dist/, which any static host can serve.
// Relative asset paths let it live at a domain root or under a sub-path (such as GitHub Pages).
export default defineConfig({
  plugins: [svelte()],
  base: './',
  build: { outDir: 'dist', emptyOutDir: true },
  server: { port: 5180, strictPort: true },
  preview: { port: 5180, strictPort: true },
});
