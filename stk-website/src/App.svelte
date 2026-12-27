<script lang="ts">
  import { plugins } from './plugins';
  import PluginRow from './lib/PluginRow.svelte';
  import SiteHeader from './lib/SiteHeader.svelte';
  import SiteFooter from './lib/SiteFooter.svelte';
</script>

<SiteHeader />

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

  <section class="tools">
    <h2>Tools</h2>
    <article>
      <div class="about">
        <h3>Chat Overlay</h3>
        <p>Show your Twitch, YouTube and Kick chat on stream. Set it up here and add one link to OBS.</p>
      </div>
      <a class="button open" href="./overlays/">Get started</a>
    </article>
  </section>

  <section class="install">
    <h2>Installing plugins</h2>
    <p class="needs">Needs OBS Studio 32 or later.</p>
    <ol>
      <li>Close OBS.</li>
      <li>Paste <code>%ProgramData%\obs-studio\plugins</code> into File Explorer's address bar and press Enter. If it says the folder doesn't exist, create the <code>plugins</code> folder inside <code>obs-studio</code>.</li>
      <li>Extract the downloaded zip into that folder, so it holds a folder named after the plugin, such as <code>stk-chat</code>.</li>
      <li>Start OBS and open the plugin from the <strong>Docks</strong> menu.</li>
    </ol>
    <p class="note">Using portable OBS? Extract into the <code>plugins</code> folder inside your OBS folder instead, next to <code>bin</code> and <code>data</code>.</p>
  </section>
</main>

<SiteFooter />

<style>
  .intro { padding: 72px 0 56px; display: flex; flex-direction: column; gap: 16px; }
  h1 { margin: 0; font-size: 32px; line-height: 40px; font-weight: 600; letter-spacing: -0.01em; }
  .intro p { margin: 0; max-width: 560px; color: var(--muted); font-size: 17px; line-height: 28px; }

  .plugins { padding-bottom: 56px; display: flex; flex-direction: column; }

  /* Laid out as a PluginRow. */
  .tools { padding-bottom: 56px; }
  article { border-block: 1px solid var(--line); padding: 28px 0; display: flex; flex-wrap: wrap; gap: 20px 32px; align-items: flex-start; }
  .about { flex: 999 1 360px; min-width: 0; display: flex; flex-direction: column; gap: 10px; }
  h3 { margin: 0; font-size: 18px; line-height: 26px; font-weight: 600; }
  .about p { margin: 0; color: var(--muted); }
  .open { flex: 0 0 200px; }

  .install { padding-bottom: 96px; color: var(--muted); }
  .install p { margin: 0; }
  .install ol { margin: 12px 0; padding-left: 22px; display: flex; flex-direction: column; gap: 8px; }
  .install li::marker { font: 400 13px var(--mono); }
  .install strong { color: var(--text); font-weight: 600; }
  .install .note { font-size: 13px; line-height: 20px; }
  code {
    font: 400 13px var(--mono);
    color: var(--text);
    background: var(--raised);
    padding: 1px 5px;
    border-radius: 3px;
    overflow-wrap: anywhere;
  }
  h2 { margin: 0 0 16px; font-size: 22px; line-height: 30px; font-weight: 600; letter-spacing: -0.01em; color: var(--text); }
</style>
