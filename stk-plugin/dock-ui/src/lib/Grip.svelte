<script lang="ts">
  // The drag handle of a reorderable row. Dragging is the row's job (Reorderable); this adds the keyboard:
  // the arrow keys move the row up or down.
  let {
    name,
    position,
    count,
    disabled = false,
    onmove,
  }: { name: string; position: number; count: number; disabled?: boolean; onmove: (toIndex: number) => void } =
    $props();

  function moveKey(e: KeyboardEvent) {
    if (e.key === 'ArrowUp' && position > 0) {
      e.preventDefault();
      onmove(position - 1);
    } else if (e.key === 'ArrowDown' && position < count - 1) {
      e.preventDefault();
      onmove(position + 1);
    }
  }
</script>

<button
  type="button"
  class="grip"
  {disabled}
  onkeydown={moveKey}
  aria-label="Reorder {name}, position {position + 1} of {count}. Use the arrow keys."
  title="Drag to reorder"
>
  <svg width="14" height="14" viewBox="0 0 24 24" fill="currentColor" aria-hidden="true">
    <circle cx="9" cy="5" r="1.6" /><circle cx="15" cy="5" r="1.6" />
    <circle cx="9" cy="12" r="1.6" /><circle cx="15" cy="12" r="1.6" />
    <circle cx="9" cy="19" r="1.6" /><circle cx="15" cy="19" r="1.6" />
  </svg>
</button>

<style>
  .grip {
    flex: none;
    width: 14px;
    height: 28px;
    display: grid;
    place-items: center;
    padding: 0;
    border: 0;
    border-radius: 3px;
    background: none;
    color: var(--faint);
    cursor: grab;
  }
  .grip:hover:not(:disabled) { color: var(--text); background: var(--raised); }
  .grip:disabled { cursor: default; opacity: 0.4; }
  .grip:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
