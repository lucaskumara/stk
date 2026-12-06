<script lang="ts">
  // An on/off switch in a row's 40px slot.
  let {
    checked,
    label,
    disabled = false,
    onclick,
  }: { checked: boolean; label: string; disabled?: boolean; onclick: () => void } = $props();
</script>

<span class="slot">
  <button type="button" role="switch" class="sw" aria-checked={checked} {disabled} aria-label={label} {onclick}
    ><span class="knob"></span></button
  >
</span>

<style>
  .slot { width: 40px; height: 32px; flex: none; display: flex; justify-content: center; align-items: center; }

  .sw {
    position: relative;
    flex: none;
    width: 34px;
    height: 20px;
    padding: 0;
    border: 1px solid var(--line-strong);
    border-radius: 10px;
    background: var(--raised);
    cursor: pointer;
    transition: background 0.15s, border-color 0.15s;
  }
  .knob {
    position: absolute;
    top: 2px;
    left: 2px;
    width: 14px;
    height: 14px;
    border-radius: 50%;
    background: var(--faint);
    transition: transform 0.15s, background 0.15s;
  }
  .sw[aria-checked='true'] { background: var(--track-on); border-color: var(--track-on); }
  .sw[aria-checked='true'] .knob { transform: translateX(14px); background: var(--bg); }
  .sw:hover:not(:disabled) { border-color: var(--faint); }
  .sw[aria-checked='true']:hover:not(:disabled) { background: var(--track-on-hover); border-color: var(--track-on-hover); }
  .sw:disabled { cursor: default; opacity: 0.35; }
  .sw:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
