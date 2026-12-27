<script lang="ts">
  import PlatformIcon from './PlatformIcon.svelte';

  // The three platform marks on raised tiles.
  // Decorative: the plugin's description names the platforms.
</script>

<div class="logos" aria-hidden="true">
  <span class="tile"><PlatformIcon platform="twitch" size={17} /></span>
  <span class="tile"><PlatformIcon platform="youtube" size={18} /></span>
  <span class="tile"><PlatformIcon platform="kick" size={16} /></span>
</div>

<style>
  .logos { display: flex; gap: 6px; padding-top: 4px; }
  .tile {
    width: 28px;
    height: 28px;
    display: grid;
    place-items: center;
    border-radius: 4px;
    background: var(--raised);
  }
</style>
