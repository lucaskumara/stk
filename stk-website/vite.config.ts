import { defineConfig, type Plugin } from 'vite';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import { repo } from './src/repo.ts';

// What the page needs from one GitHub Release. Kept in step with src/releases.d.ts.
interface Release {
  tag: string;
  notesUrl: string;
  zip: { url: string; bytes: number } | null;
}

// Looks up the repo's published releases once, when the site is built (or the dev server starts),
// and hands them to the page as `virtual:releases`. Visitors' browsers never call GitHub.
// In CI a failed lookup fails the build, so the live site keeps its last good version;
// in dev it only warns.
function githubReleases(): Plugin {
  const id = 'virtual:releases';
  const resolved = '\0' + id;
  let isBuild = false;

  async function fetchReleases(): Promise<Release[]> {
    const headers: Record<string, string> = { Accept: 'application/vnd.github+json' };
    if (process.env.GITHUB_TOKEN) headers.Authorization = `Bearer ${process.env.GITHUB_TOKEN}`;
    const res = await fetch(`https://api.github.com/repos/${repo}/releases?per_page=100`, { headers });
    if (!res.ok) throw new Error(`GitHub releases: HTTP ${res.status}`);
    const list = (await res.json()) as any[];
    return list
      .filter((r) => !r.draft && !r.prerelease)
      .map((r) => {
        const zip = (r.assets as any[]).find((a) => a.name.toLowerCase().endsWith('.zip'));
        return {
          tag: r.tag_name,
          notesUrl: r.html_url,
          zip: zip ? { url: zip.browser_download_url, bytes: zip.size } : null,
        };
      });
  }

  return {
    name: 'stk-github-releases',
    configResolved(config) {
      isBuild = config.command === 'build';
    },
    resolveId: (source) => (source === id ? resolved : undefined),
    async load(moduleId) {
      if (moduleId !== resolved) return;
      let releases: Release[] = [];
      try {
        releases = await fetchReleases();
      } catch (err) {
        if (isBuild) throw err;
        this.warn(`Showing no releases: ${(err as Error).message}`);
      }
      return `export const releases = ${JSON.stringify(releases)};`;
    },
  };
}

// `npm run build` writes the static pages to dist/, which wrangler.jsonc publishes along with the server code
// (worker/).
export default defineConfig({
  plugins: [svelte(), githubReleases()],
  base: './',
  build: {
    outDir: 'dist',
    emptyOutDir: true,
    // One HTML file per page: the download page, the overlay builder, the overlay itself, and the legal pages.
    rolldownOptions: { input: ['index.html', 'overlays/index.html', 'overlays/chat/index.html', 'privacy/index.html', 'terms/index.html'] },
  },
  // In dev the server code runs on its own, with `npm run dev:server`.
  server: { port: 5180, strictPort: true, proxy: { '/api': 'http://localhost:8787' } },
  preview: { port: 5180, strictPort: true },
});
