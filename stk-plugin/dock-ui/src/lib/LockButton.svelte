<script lang="ts">
  // Locks a row against changes, in a row's 32px slot.
  let {
    locked,
    name,
    disabled = false,
    onclick,
  }: { locked: boolean; name: string; disabled?: boolean; onclick: () => void } = $props();
</script>

<span class="slot">
  <button
    type="button"
    class="lock"
    class:locked
    {disabled}
    aria-label="{locked ? 'Unlock' : 'Lock'} {name}"
    aria-pressed={locked}
    title="{locked ? 'Unlock' : 'Lock'} {name}"
    {onclick}
  >
    <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
      <rect width="18" height="11" x="3" y="11" rx="2" ry="2" />
      <path d={locked ? 'M7 11V7a5 5 0 0 1 10 0v4' : 'M7 11V7a5 5 0 0 1 9.9-1'} />
    </svg>
  </button>
</span>

<style>
  .slot { width: 32px; height: 32px; flex: none; display: flex; justify-content: center; align-items: center; }

  .lock {
    width: 32px;
    height: 32px;
    display: grid;
    place-items: center;
    padding: 0;
    border: 0;
    border-radius: 4px;
    background: none;
    color: var(--muted);
    cursor: pointer;
  }
  .lock:hover:not(:disabled) { background: var(--raised); color: var(--text); }
  .lock.locked { color: var(--text); }
  .lock:disabled { cursor: default; opacity: 0.4; }
  .lock:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
