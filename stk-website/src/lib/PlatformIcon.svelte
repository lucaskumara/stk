<script lang="ts">
  import type { Platform } from './overlay/messages';

  // The platform marks, drawn as in the docks' Logo.svelte. Without a label they are decorative.
  let { platform, size, label }: { platform: Platform; size: number | string; label?: string } = $props();
</script>

{#if platform === 'twitch'}
  <svg viewBox="0 0 24 24" width={size} height={size} aria-label={label} role={label ? 'img' : undefined}>
    <path fill="#a970ff" d="M5.5 3 4 6.5v12.5h4.5V21.5h2.5l2.5-2.5h3.5L21 15V3H5.5Zm13.5 11-2.5 2.5h-4L10 19v-2.5H6.5V5H19v9Z" />
    <path fill="#a970ff" d="M15.5 7.5h2v5h-2zM11 7.5h2v5h-2z" />
  </svg>
{:else if platform === 'youtube'}
  <svg viewBox="0 0 24 24" width={size} height={size} aria-label={label} role={label ? 'img' : undefined}>
    <rect x="2" y="5" width="20" height="14" rx="4.5" fill="#ff3b3b" />
    <path fill="#fff" d="m10 8.8 5.6 3.2-5.6 3.2z" />
  </svg>
{:else if platform === 'kick'}
  <svg viewBox="2 2 20 20" width={size} height={size} aria-label={label} role={label ? 'img' : undefined}>
    <path fill="#53fc18" d="M4 4h5v5h2V6h2V4h5v5h-2v2h-2v2h2v2h2v5h-5v-2h-2v-3H9v5H4z" />
  </svg>
{/if}
