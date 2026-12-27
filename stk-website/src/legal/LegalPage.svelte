<script lang="ts">
  import type { Snippet } from 'svelte';
  import SiteHeader from '../lib/SiteHeader.svelte';
  import SiteFooter from '../lib/SiteFooter.svelte';

  let { title, updated, children }: { title: string; updated: string; children: Snippet } = $props();
</script>

<SiteHeader home="../" />

<main class="column">
  <h1>{title}</h1>
  <p>Last updated {updated}</p>
  {@render children()}
</main>

<SiteFooter home="../" />

<style>
  main { padding-top: 56px; padding-bottom: 96px; color: var(--muted); }
  h1 { margin: 0 0 16px; font-size: 32px; line-height: 40px; font-weight: 600; letter-spacing: -0.01em; color: var(--text); }
  /* Global under <main>, since the text comes from the page using this. */
  main :global(h2) { margin: 40px 0 12px; font-size: 18px; line-height: 26px; font-weight: 600; color: var(--text); }
  main :global(p) { margin: 0 0 12px; }
  main :global(ul) { margin: 0 0 12px; padding-left: 20px; display: flex; flex-direction: column; gap: 8px; }
  main :global(strong) { color: var(--text); font-weight: 600; }
</style>
