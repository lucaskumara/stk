<script lang="ts">
  import { onMount } from 'svelte';
  import { connect, send } from './bridge';
  import Reorderable from '../lib/Reorderable.svelte';
  import { reorder } from '../lib/reorder';
  import PlatformRow from './PlatformRow.svelte';
  import type { DockState, PlatformId } from './types';

  let dock = $state<DockState | null>(null);
  let openId = $state<PlatformId | null>(null);

  onMount(() =>
    connect((next) => {
      dock = next;
      const open = next.platforms.find((p) => p.id === openId);
      if (next.streaming || !open || open.locked || open.id === next.main.platformId) openId = null;
    }),
  );

  const mainId = $derived(dock?.main.platformId ?? null);
  const streaming = $derived(!!dock?.streaming);
  const mainLive = $derived(
    !!dock?.streaming && (mainId ? dock.platforms.find((p) => p.id === mainId)?.state === 'live' : true),
  );

  function move(id: PlatformId, toIndex: number) {
    if (!dock) return;
    // Reorder right away; OBS's next state push confirms it.
    dock.platforms = reorder(dock.platforms, id, toIndex);
    void send({ type: 'setOrder', order: dock.platforms.map((item) => item.id) });
  }
</script>

{#if dock}
  <div class="dock">
    <header>
      <span class="mark">STK</span>
      <span class="title">Multistream</span>
      <span class="grow"></span>
      {#if dock.streaming}
        <span class="state live"><span class="dot"></span>Live</span>
      {:else}
        <span class="state"><span class="dot"></span>Offline</span>
      {/if}
    </header>

    {#if !mainId}
      <!-- OBS is set to a service other than our three: it still streams as the main stream. -->
      <div class="obs">
        <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <path d="M4.9 19.1C1 15.2 1 8.8 4.9 4.9" /><path d="M7.8 16.2c-2.3-2.3-2.3-6.1 0-8.5" />
          <circle cx="12" cy="12" r="2" /><path d="M16.2 7.8c2.3 2.3 2.3 6.1 0 8.5" />
          <path d="M19.1 4.9C23 8.8 23 15.1 19.1 19" />
        </svg>
        <span class="muted">OBS</span>
        <span class="service">{dock.main.displayName || 'Not set'}</span>
        <span class="muted">{dock.streaming && !mainLive ? 'Connecting…' : 'Main stream'}</span>
      </div>
    {/if}

    <Reorderable items={dock.platforms} canDrag={(platform) => !streaming && openId !== platform.id} onmove={move}>
      {#snippet row(platform, i, count)}
        <PlatformRow
          {platform}
          isMain={platform.id === mainId}
          {streaming}
          open={openId === platform.id}
          position={i}
          {count}
          ontoggleopen={(next) => (openId = next ? platform.id : null)}
          onmove={(to) => move(platform.id, to)}
        />
      {/snippet}
    </Reorderable>
  </div>
{/if}

<style>
  .dock { height: 100%; display: flex; flex-direction: column; overflow: hidden; }

  header {
    height: 40px;
    flex: none;
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 0 14px;
    border-bottom: 1px solid var(--line);
  }
  .mark {
    background: var(--text);
    color: #0d0d0e;
    font: 700 11px/11px var(--mono);
    letter-spacing: 0.04em;
    padding: 4px 5px;
    border-radius: 3px;
  }
  .title { font-weight: 600; }
  .grow { flex-grow: 1; }
  .state { display: flex; align-items: center; gap: 6px; color: var(--muted); font-weight: 600; }
  .state .dot { width: 7px; height: 7px; border-radius: 50%; background: var(--faint); }
  .state.live { color: var(--red); }
  .state.live .dot { background: var(--red); }

  .obs {
    flex: none;
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 6px 14px;
    border-bottom: 1px solid var(--line);
    font-size: 12px;
    line-height: 16px;
    color: var(--muted);
  }
  .service {
    flex-grow: 1;
    min-width: 0;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
    font-family: var(--mono);
    color: var(--text);
  }

</style>
