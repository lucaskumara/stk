<script lang="ts">
  // Dev only: controls for the mock OBS. Never part of the shipped dock.
  import { onMount } from 'svelte';
  import type { LiveStatus } from '../lib/types';
  import { mock } from './mock-obs';

  let result = $state<LiveStatus>(mock.youtubeResult);
  let slots = $state(mock.slots);
  let width = $state(320);

  onMount(() => {
    const sync = () => (slots = mock.slots);
    mock.listeners.add(sync);
    return () => mock.listeners.delete(sync);
  });

  $effect(() => {
    document.documentElement.style.setProperty('--dev-dock-width', `${width}px`);
  });
</script>

<aside class="dev">
  <h2>Mock OBS</h2>

  <label>
    Next YouTube check finds
    <select bind:value={result} onchange={() => (mock.youtubeResult = result)}>
      <option value="live">A live stream</option>
      <option value="offline">Nothing live</option>
      <option value="notFound">No such channel</option>
      <option value="failed">A network error</option>
    </select>
  </label>
  <button onclick={() => mock.checkYouTube()}>Run the YouTube check</button>
  <button onclick={() => mock.reset()}>Clear all channels</button>

  <div>
    OBS shows chats at:
    {#each slots as s (s.id)}<p>{s.id}: {s.x},{s.y} {s.w}×{s.h}</p>{:else}<p>(none)</p>{/each}
  </div>

  <label>
    Dock width: {width}px
    <input type="range" min="220" max="1000" bind:value={width} />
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
  p { margin: 0; }
  label { display: grid; gap: 4px; }
  button, select { font: inherit; padding: 5px 8px; border-radius: 6px; }
</style>
