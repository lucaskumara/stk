<script lang="ts">
  import { plugins, repoUrl } from './plugins';
  import PluginRow from './lib/PluginRow.svelte';
</script>

<div class="bar">
  <header class="column">
    <span class="mark">STK</span>
    <span class="name">Stream Toolkit</span>
  </header>
</div>

<main class="column">
  <section class="intro">
    <h1>OBS plugins for streamers</h1>
    <p>Stream to Twitch, YouTube and Kick at once, and keep all three chats in one dock. Both are free, open source and run inside OBS Studio.</p>
  </section>

  <section class="plugins">
    <h2>Plugins</h2>
    {#each plugins as plugin (plugin.name)}
      <PluginRow {plugin} />
    {/each}
  </section>
</main>

<div class="bar bottom">
  <footer class="column">
    <a href={repoUrl}>GitHub</a>
    <span>Not affiliated with OBS, Twitch, YouTube or Kick.</span>
  </footer>
</div>

<style>
  .column { max-width: 720px; margin: 0 auto; padding: 0 24px; }

  .bar { border-bottom: 1px solid var(--line); }
  .bar.bottom { border-bottom: 0; border-top: 1px solid var(--line); }

  header { height: 64px; display: flex; align-items: center; gap: 10px; }
  .mark {
    background: var(--text);
    color: #0d0d0e;
    font: 700 12px/12px var(--mono);
    letter-spacing: 0.04em;
    padding: 5px 6px;
    border-radius: 3px;
  }
  .name { font-weight: 600; }

  .intro { padding: 72px 0 56px; display: flex; flex-direction: column; gap: 16px; }
  h1 { margin: 0; font-size: 32px; line-height: 40px; font-weight: 600; letter-spacing: -0.01em; }
  .intro p { margin: 0; max-width: 560px; color: var(--muted); font-size: 17px; line-height: 28px; }

  .plugins { padding-bottom: 96px; display: flex; flex-direction: column; }
  h2 { margin: 0 0 12px; font-size: 13px; line-height: 19px; font-weight: 600; color: var(--muted); }

  footer {
    padding-top: 24px;
    padding-bottom: 24px;
    display: flex;
    flex-wrap: wrap;
    gap: 8px 24px;
    justify-content: space-between;
    color: var(--muted);
    font-size: 13px;
    line-height: 19px;
  }
</style>
