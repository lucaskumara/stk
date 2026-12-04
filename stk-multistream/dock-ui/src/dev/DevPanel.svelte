<script lang="ts">
  // Dev only: controls for the mock OBS. Never part of the shipped dock.
  import { onMount } from 'svelte';
  import type { PlatformId } from '../lib/types';
  import { mock, type MainChoice } from './mock-obs';

  let main = $state<MainChoice>(mock.main);
  let streaming = $state(false);
  let failing = $state<PlatformId[]>([]);
  let width = $state(320);

  onMount(() => {
    const sync = () => (streaming = mock.isStreaming);
    mock.listeners.add(sync);
    return () => mock.listeners.delete(sync);
  });

  $effect(() => {
    document.documentElement.style.setProperty('--dev-dock-width', `${width}px`);
  });

  const ids: PlatformId[] = ['twitch', 'youtube', 'kick'];
</script>

<aside class="dev">
  <h2>Mock OBS</h2>

  <label>
    Settings › Stream service
    <select bind:value={main} onchange={() => mock.setMain(main)} disabled={streaming}>
      <option value="twitch">Twitch</option>
      <option value="youtube">YouTube</option>
      <option value="kick">Kick</option>
      <option value="other">Another service (Facebook Live)</option>
      <option value="none">Nothing set</option>
    </select>
  </label>

  <button onclick={() => (streaming ? mock.stopStreaming() : mock.startStreaming())}>
    {streaming ? 'Stop Streaming' : 'Start Streaming'}
  </button>

  <fieldset>
    <legend>Fail to connect on next start</legend>
    {#each ids as id}
      <label class="check">
        <input
          type="checkbox"
          checked={failing.includes(id)}
          onchange={(e) => {
            if (e.currentTarget.checked) mock.failing.add(id);
            else mock.failing.delete(id);
            failing = [...mock.failing];
          }}
        />
        {id}
      </label>
    {/each}
  </fieldset>

  <fieldset>
    <legend>Drop a live connection</legend>
    <div class="btns">
      {#each ids as id}<button onclick={() => mock.dropConnection(id)} disabled={!streaming}>{id}</button>{/each}
    </div>
  </fieldset>

  <label>
    Dock width: {width}px
    <input type="range" min="220" max="520" bind:value={width} />
  </label>
</aside>

<style>
  :global(body.dev) { display: flex; gap: 24px; padding: 24px; background: #0e0f12; min-height: 100vh; margin: 0; }
  :global(body.dev #app) {
    width: var(--dev-dock-width, 320px);
    height: 560px;
    flex: none;
    align-self: flex-start;
    background: var(--bg);
    outline: 1px dashed #ffffff22;
  }
  .dev {
    order: 2;
    display: grid;
    gap: 12px;
    align-content: start;
    width: 240px;
    padding: 14px;
    border-radius: 10px;
    background: #fff1;
    color: #ccc;
    font-size: 12px;
    user-select: none;
  }
  h2 { margin: 0; font-size: 13px; color: #fff; }
  label { display: grid; gap: 4px; }
  .check { display: flex; align-items: center; gap: 6px; }
  fieldset { border: 1px solid #fff2; border-radius: 8px; display: grid; gap: 4px; padding: 6px 10px 10px; }
  .btns { display: flex; gap: 4px; }
  button, select { font: inherit; padding: 5px 8px; border-radius: 6px; }
</style>
