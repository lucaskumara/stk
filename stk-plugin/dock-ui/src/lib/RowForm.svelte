<script lang="ts">
  import type { Snippet } from 'svelte';

  // The form that opens under a row: its fields (children), an error, an optional link that opens a
  // platform page, and Save.
  let {
    onsubmit,
    saving,
    error,
    linkText = '',
    onlink,
    children,
  }: {
    onsubmit: (e: SubmitEvent) => void;
    saving: boolean;
    error: string;
    linkText?: string;
    onlink?: () => void;
    children: Snippet;
  } = $props();
</script>

<form class="form" {onsubmit} autocomplete="off">
  {@render children()}
  {#if error}<p class="error" role="alert">{error}</p>{/if}
  <div class="actions">
    {#if linkText && onlink}
      <button type="button" class="link" onclick={onlink}>
        {linkText}
        <svg width="12" height="12" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <path d="M15 3h6v6" /><path d="M10 14 21 3" /><path d="M18 13v6a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h6" />
        </svg>
      </button>
    {:else}
      <span></span>
    {/if}
    <button type="submit" class="save" disabled={saving}>Save</button>
  </div>
</form>

<style>
  .form { display: flex; flex-direction: column; gap: 12px; padding: 6px 8px 8px 0; }
  /* The fields come from the row, so these reach into its markup. */
  .form :global(.field) { display: flex; flex-direction: column; gap: 6px; }
  .form :global(.flabel) { font-size: 12px; line-height: 16px; font-weight: 600; color: var(--muted); }
  .form :global(.help) { margin: 0; font-size: 12px; line-height: 16px; color: var(--muted); }
  .form :global(input) {
    width: 100%;
    height: 32px;
    padding: 0 10px;
    border: 1px solid var(--line-strong);
    border-radius: 4px;
    background: var(--raised);
    color: var(--text);
    font: 13px var(--mono);
    outline: none;
  }
  .form :global(input:focus) { border-color: var(--text); }
  .error { margin: 0; font-size: 12px; line-height: 16px; color: var(--red); }

  .actions { display: flex; align-items: center; justify-content: space-between; }
  .link {
    display: flex;
    align-items: center;
    gap: 4px;
    padding: 0;
    border: 0;
    background: none;
    color: var(--muted);
    font-size: 12px;
    line-height: 16px;
    cursor: pointer;
  }
  .link:hover { color: var(--text); }
  .save {
    height: 32px;
    padding: 0 14px;
    border: 0;
    border-radius: 4px;
    background: var(--text);
    color: var(--bg);
    font-weight: 600;
    cursor: pointer;
  }
  .save:hover:not(:disabled) { background: #fff; }
  .save:disabled { opacity: 0.6; cursor: default; }
  button:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
