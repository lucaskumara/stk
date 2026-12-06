<script lang="ts" generics="T extends { id: string }">
  import type { Snippet } from 'svelte';

  // A list whose rows can be dragged into a new order. Each row is drawn by `row(item, index, count)`;
  // `onmove` gets the dragged item's id and the index it was dropped at.
  let {
    items,
    canDrag,
    onmove,
    row,
  }: {
    items: T[];
    canDrag: (item: T) => boolean;
    onmove: (id: T['id'], toIndex: number) => void;
    row: Snippet<[T, number, number]>;
  } = $props();

  let dragId = $state<T['id'] | null>(null);
  let overId = $state<T['id'] | null>(null);

  function dragEnd() {
    dragId = overId = null;
  }
</script>

<div class="list" role="list">
  {#each items as item, i (item.id)}
    <div
      class="row"
      class:dragging={dragId === item.id}
      class:drop-target={overId === item.id && dragId && dragId !== item.id}
      role="listitem"
      draggable={canDrag(item) ? 'true' : 'false'}
      ondragstart={(e) => {
        e.dataTransfer!.effectAllowed = 'move';
        dragId = item.id;
      }}
      ondragover={(e) => {
        if (!dragId) return;
        e.preventDefault();
        overId = item.id;
      }}
      ondrop={(e) => {
        e.preventDefault();
        if (dragId) onmove(dragId, i);
        dragEnd();
      }}
      ondragend={dragEnd}
    >
      {@render row(item, i, items.length)}
    </div>
  {/each}
</div>

<style>
  .list { flex-grow: 1; min-height: 0; overflow-y: auto; }
  .row { padding: 6px 6px 6px 14px; border-bottom: 1px solid var(--line); }
  .row.dragging { opacity: 0.5; }
  .row.drop-target { box-shadow: inset 0 2px 0 var(--text); }
</style>
