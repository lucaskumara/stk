<script lang="ts">
  import type { Plugin } from '../plugins';
  import PlatformLogos from './PlatformLogos.svelte';

  let { plugin }: { plugin: Plugin } = $props();
  const latest = $derived(plugin.latest);
  const download = $derived(plugin.latest?.download ?? null);
</script>

<article>
  <div class="about">
    <div class="title">
      <h3>{plugin.name}</h3>
      {#if latest}<span class="version">v{latest.version}</span>{/if}
    </div>
    <div class="text">
      <p>{plugin.description}</p>
      <p class="note">Windows only for now.</p>
    </div>
    <PlatformLogos />
  </div>

  <div class="get">
    {#if download}
      <a class="download" href={download.url}>
        <svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <path d="M12 15V3" />
          <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4" />
          <path d="m7 10 5 5 5-5" />
        </svg>
        Download
      </a>
    {:else}
      <span class="download disabled" aria-disabled="true">Not released yet</span>
    {/if}
    {#if latest}
      <div class="meta">
        <span class="size">{download?.size ?? ''}</span>
        <a href={latest.notesUrl}>Release notes</a>
      </div>
    {/if}
  </div>
</article>

<style>
  article {
    border-top: 1px solid var(--line);
    padding: 28px 0;
    display: flex;
    flex-wrap: wrap;
    gap: 20px 32px;
    align-items: flex-start;
  }
  article:last-child { border-bottom: 1px solid var(--line); }

  .about { flex: 999 1 360px; min-width: 0; display: flex; flex-direction: column; gap: 10px; }
  .title { display: flex; align-items: baseline; gap: 10px; flex-wrap: wrap; }
  h3 { margin: 0; font-size: 18px; line-height: 26px; font-weight: 600; }
  .version { font: 400 12px/18px var(--mono); color: var(--muted); }
  .text { display: flex; flex-direction: column; gap: 2px; }
  p { margin: 0; color: var(--muted); }
  .note { font-size: 13px; line-height: 20px; }

  .get { flex: 0 0 200px; max-width: 100%; display: flex; flex-direction: column; gap: 10px; }
  .download {
    height: 44px;
    padding: 0 16px;
    white-space: nowrap;
    display: flex;
    align-items: center;
    justify-content: center;
    gap: 8px;
    background: var(--text);
    color: var(--bg);
    font-size: 14px;
    font-weight: 600;
    text-decoration: none;
    border-radius: 4px;
  }
  a.download:hover { background: #fff; color: var(--bg); }
  .download.disabled { opacity: 0.4; cursor: not-allowed; }

  .meta { display: flex; justify-content: space-between; gap: 8px; font-size: 13px; line-height: 19px; }
  .size { color: var(--muted); }
</style>
