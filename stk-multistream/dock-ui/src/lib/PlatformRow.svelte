<script lang="ts">
  import { untrack } from 'svelte';
  import { send } from './bridge';
  import Logo from './Logo.svelte';
  import type { PlatformState } from './types';
  import { checkServerUrl, checkStreamKey } from './validation';

  let {
    platform,
    isMain,
    streaming,
    open,
    position,
    count,
    ontoggleopen,
    onmove,
  }: {
    platform: PlatformState;
    isMain: boolean;
    streaming: boolean;
    open: boolean;
    position: number;
    count: number;
    ontoggleopen: (open: boolean) => void;
    onmove: (toIndex: number) => void;
  } = $props();

  // Saved values never come back to the page. A set-up platform shows this in its password fields so
  // the user can see something is saved; it is never sent, because untouched fields are left out of save.
  const MASK = 'xxxxxxxxxxxxxxxxxxxx';

  const nameDisabled = $derived(isMain || streaming || platform.locked);
  const switchDisabled = $derived(streaming || platform.locked || !platform.configured);

  // Being live is shown once, in the dock header; a live row keeps its offline text.
  const status = $derived.by(() => {
    const idle = isMain ? { text: 'Configure in OBS settings', alert: false, title: '' } : null;
    if (!streaming || (!isMain && (!platform.enabled || !platform.configured))) return idle;
    switch (platform.state) {
      case 'connecting': return { text: 'Connecting…', alert: false, title: '' };
      case 'reconnecting': return { text: 'Reconnecting…', alert: false, title: '' };
      case 'error': return { text: 'Failed', alert: true, title: platform.message };
      default: return idle;
    }
  });

  let server = $state('');
  let key = $state('');
  let serverTouched = $state(false);
  let keyTouched = $state(false);
  let error = $state('');
  let saving = $state(false);

  // Fresh fields each time the row opens. Untracked so a state push from OBS doesn't wipe typing.
  $effect(() => {
    if (!open) return;
    const configured = untrack(() => platform.configured);
    server = configured ? MASK : '';
    key = configured ? MASK : '';
    serverTouched = keyTouched = false;
    error = '';
  });

  function selectIfMasked(e: FocusEvent & { currentTarget: HTMLInputElement }, touched: boolean) {
    // Typing over the dots replaces the saved value rather than appending to the stand-in.
    if (!touched && platform.configured) e.currentTarget.select();
  }

  async function save(e: SubmitEvent) {
    e.preventDefault();
    const command: { serverUrl?: string; streamKey?: string } = {};
    if (platform.needsServer && (serverTouched || !platform.configured)) command.serverUrl = server.trim();
    if (keyTouched || !platform.configured) command.streamKey = key.trim();

    error =
      (command.serverUrl !== undefined ? checkServerUrl(command.serverUrl) : '') ||
      (command.streamKey !== undefined ? checkStreamKey(command.streamKey) : '');
    if (error) return;
    if (command.serverUrl === undefined && command.streamKey === undefined) {
      ontoggleopen(false);
      return;
    }

    saving = true;
    const problem = await send({ type: 'save', id: platform.id, ...command });
    saving = false;
    if (problem) error = problem;
    else ontoggleopen(false);
  }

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

<div class="head">
  <button
    type="button"
    class="grip"
    disabled={streaming}
    onkeydown={moveKey}
    aria-label="Reorder {platform.name}, position {position + 1} of {count}. Use the arrow keys."
    title="Drag to reorder"
  >
    <svg width="14" height="14" viewBox="0 0 24 24" fill="currentColor" aria-hidden="true">
      <circle cx="9" cy="5" r="1.6" /><circle cx="15" cy="5" r="1.6" />
      <circle cx="9" cy="12" r="1.6" /><circle cx="15" cy="12" r="1.6" />
      <circle cx="9" cy="19" r="1.6" /><circle cx="15" cy="19" r="1.6" />
    </svg>
  </button>

  <button
    type="button"
    class="pname"
    disabled={nameDisabled}
    aria-expanded={isMain ? undefined : open}
    title={isMain ? undefined : platform.locked ? `Unlock to change ${platform.name}` : `${platform.name} settings`}
    onclick={() => ontoggleopen(!open)}
  >
    <Logo id={platform.id} muted={!isMain && !platform.configured} />
    <span class="name">{platform.name}</span>
  </button>

  {#if status}
    <span class="status" class:alert={status.alert} class:main={isMain} title={status.title || undefined}>{status.text}</span>
  {/if}

  {#if !isMain}
    <span class="slot switch-slot">
      <button
        type="button"
        role="switch"
        class="sw"
        aria-checked={platform.enabled}
        disabled={switchDisabled}
        aria-label={platform.configured ? `Stream to ${platform.name}` : `Add a ${platform.name} stream key first`}
        onclick={() => send({ type: 'setEnabled', id: platform.id, enabled: !platform.enabled })}
      ><span class="knob"></span></button>
    </span>
    <span class="slot">
      <button
        type="button"
        class="lock"
        class:locked={platform.locked}
        disabled={streaming}
        aria-label="{platform.locked ? 'Unlock' : 'Lock'} {platform.name}"
        aria-pressed={platform.locked}
        onclick={() => {
          if (!platform.locked && open) ontoggleopen(false);
          send({ type: 'setLocked', id: platform.id, locked: !platform.locked });
        }}
      >
        <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <rect width="18" height="11" x="3" y="11" rx="2" ry="2" />
          <path d={platform.locked ? 'M7 11V7a5 5 0 0 1 10 0v4' : 'M7 11V7a5 5 0 0 1 9.9-1'} />
        </svg>
      </button>
    </span>
  {/if}
</div>

{#if open}
  <form class="form" onsubmit={save} autocomplete="off">
    {#if platform.needsServer}
      <label class="field">
        <span class="flabel">Stream URL</span>
        <input
          type="password"
          autocomplete="off"
          spellcheck="false"
          bind:value={server}
          oninput={() => (serverTouched = true)}
          onfocus={(e) => selectIfMasked(e, serverTouched)}
        />
      </label>
    {/if}
    <label class="field">
      <span class="flabel">Stream Key</span>
      <input
        type="password"
        autocomplete="off"
        spellcheck="false"
        bind:value={key}
        oninput={() => (keyTouched = true)}
        onfocus={(e) => selectIfMasked(e, keyTouched)}
      />
    </label>
    {#if error}<p class="error" role="alert">{error}</p>{/if}
    <div class="actions">
      <button type="button" class="link" onclick={() => send({ type: 'openKeyPage', id: platform.id })}>
        Find my key
        <svg width="12" height="12" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <path d="M15 3h6v6" /><path d="M10 14 21 3" /><path d="M18 13v6a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h6" />
        </svg>
      </button>
      <button type="submit" class="save" disabled={saving}>Save</button>
    </div>
  </form>
{/if}

<style>
  .head { display: flex; align-items: center; gap: 8px; min-height: 36px; }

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

  .pname {
    flex-grow: 1;
    display: flex;
    align-items: center;
    gap: 10px;
    min-width: 0;
    padding: 4px;
    margin: -4px;
    border: 0;
    border-radius: 4px;
    background: none;
    text-align: left;
    cursor: pointer;
  }
  .pname:hover:not(:disabled) { background: var(--raised); }
  .pname:disabled { cursor: default; }
  .name { font-weight: 600; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }

  .status { font-size: 12px; line-height: 16px; color: var(--muted); white-space: nowrap; }
  .status.alert { color: var(--red); }
  /* The main row has no lock; end its text where the other rows' lock icons end (32px slot, 15px icon). */
  .status.main { padding-right: 8px; }

  .slot { width: 32px; height: 32px; flex: none; display: flex; justify-content: center; align-items: center; }
  .switch-slot { width: 40px; }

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

  .form { display: flex; flex-direction: column; gap: 12px; padding: 6px 8px 8px 0; }
  .field { display: flex; flex-direction: column; gap: 6px; }
  .flabel { font-size: 12px; line-height: 16px; font-weight: 600; color: var(--muted); }
  input {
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
  input:focus { border-color: var(--text); }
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

  button:focus-visible, .sw:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
