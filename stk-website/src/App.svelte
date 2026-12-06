<script lang="ts">
  import { plugins, repoUrl } from './plugins';
  import PluginRow from './lib/PluginRow.svelte';
</script>

<div class="bar">
  <header class="column">
    <span class="mark">STK</span>
    <span class="name">Stream Toolkit</span>
    <a class="github" href={repoUrl} aria-label="STK on GitHub">
      <!-- GitHub's mark (Octicons mark-github). -->
      <svg viewBox="0 0 16 16" width="20" height="20" fill="currentColor" aria-hidden="true">
        <path d="M8 0c4.42 0 8 3.58 8 8a8.013 8.013 0 0 1-5.45 7.59c-.4.08-.55-.17-.55-.38 0-.27.01-1.13.01-2.2 0-.75-.25-1.23-.54-1.48 1.78-.2 3.65-.88 3.65-3.95 0-.88-.31-1.59-.82-2.15.08-.2.36-1.02-.08-2.12 0 0-.67-.22-2.2.82-.64-.18-1.32-.27-2-.27-.68 0-1.36.09-2 .27-1.53-1.03-2.2-.82-2.2-.82-.44 1.1-.16 1.92-.08 2.12-.51.56-.82 1.28-.82 2.15 0 3.06 1.86 3.75 3.64 3.95-.23.2-.44.55-.51 1.07-.46.21-1.61.55-2.33-.66-.15-.24-.6-.83-1.23-.82-.67.01-.27.38.01.53.34.19.73.9.82 1.13.16.45.68 1.31 2.69.94 0 .67.01 1.3.01 1.49 0 .21-.15.45-.55.37A7.995 7.995 0 0 1 0 8c0-4.42 3.58-8 8-8Z" />
      </svg>
    </a>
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

  <section class="install">
    <h2>Installing</h2>
    <p class="needs">Needs OBS Studio 32 or later.</p>
    <ol>
      <li>Close OBS.</li>
      <li>Paste <code>%ProgramData%\obs-studio\plugins</code> into File Explorer's address bar and press Enter. If it says the folder doesn't exist, create the <code>plugins</code> folder inside <code>obs-studio</code>.</li>
      <li>Extract the downloaded zip into that folder, so it holds a folder named <code>stk</code>. If you had the older <code>stk-multistream</code>, <code>stk-chat</code> or <code>stk-stream-manager</code> folders there, delete them; your settings come along.</li>
      <li>Start OBS and open the plugin from the <strong>Docks</strong> menu.</li>
    </ol>
    <p class="note">Using portable OBS? Extract into the <code>plugins</code> folder inside your OBS folder instead, next to <code>bin</code> and <code>data</code>.</p>
  </section>
</main>

<div class="bar bottom">
  <footer class="column">
    <span>Not affiliated with OBS, Twitch, YouTube or Kick.</span>
  </footer>
</div>

<style>
  /* Side padding only, so the footer's own top and bottom padding isn't overridden. */
  .column { max-width: 720px; margin: 0 auto; padding-inline: 24px; }

  .bar { border-bottom: 1px solid var(--line); }
  .bar.bottom { border-bottom: 0; border-top: 1px solid var(--line); }

  header { height: 72px; display: flex; align-items: center; gap: 12px; }
  .mark {
    background: var(--text);
    color: #0d0d0e;
    font: 700 15px/15px var(--mono);
    letter-spacing: 0.04em;
    padding: 6px 8px;
    border-radius: 4px;
  }
  .name { font-size: 18px; line-height: 26px; font-weight: 600; }

  .intro { padding: 72px 0 56px; display: flex; flex-direction: column; gap: 16px; }
  h1 { margin: 0; font-size: 32px; line-height: 40px; font-weight: 600; letter-spacing: -0.01em; }
  .intro p { margin: 0; max-width: 560px; color: var(--muted); font-size: 17px; line-height: 28px; }

  .plugins { padding-bottom: 56px; display: flex; flex-direction: column; }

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

  footer {
    padding-top: 24px;
    padding-bottom: 24px;
    display: flex;
    flex-wrap: wrap;
    gap: 8px 24px;
    justify-content: space-between;
    align-items: center;
    color: var(--muted);
    font-size: 13px;
    line-height: 19px;
  }
  .github { margin-left: auto; display: flex; padding: 6px; border-radius: 4px; }
</style>
