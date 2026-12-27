<script lang="ts">
  // The path back to the site's root, since pages sit at different depths.
  let { home = './' }: { home?: string } = $props();
</script>

<div class="bar">
  <footer class="column">
    <span>Not affiliated with OBS, Twitch, YouTube or Kick.</span>
    <nav aria-label="Legal">
      <a href="{home}privacy/">Privacy policy</a>
      <a href="{home}terms/">Terms of service</a>
    </nav>
  </footer>
</div>

<style>
  .bar { border-top: 1px solid var(--line); }
  footer {
    display: flex;
    flex-wrap: wrap;
    justify-content: space-between;
    gap: 8px 24px;
    padding-top: 24px;
    padding-bottom: 24px;
    color: var(--muted);
    font-size: 13px;
    line-height: 19px;
  }
  nav { display: flex; gap: 16px; }
</style>
