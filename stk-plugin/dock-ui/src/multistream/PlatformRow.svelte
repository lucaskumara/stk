<script lang="ts">
  import { untrack } from 'svelte';
  import { send } from './bridge';
  import Grip from '../lib/Grip.svelte';
  import LockButton from '../lib/LockButton.svelte';
  import Logo from '../lib/Logo.svelte';
  import RowForm from '../lib/RowForm.svelte';
  import Switch from '../lib/Switch.svelte';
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
    const idle = isMain ? { text: 'Configure in OBS settings', live: false, title: '' } : null;
    if (!streaming || (!isMain && (!platform.enabled || !platform.configured))) return idle;
    switch (platform.state) {
      case 'connecting': return { text: 'Connecting…', live: false, title: '' };
      case 'reconnecting': return { text: 'Reconnecting…', live: false, title: '' };
      case 'error': return { text: 'Failed', live: true, title: platform.message };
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

</script>

<div class="head">
  <Grip name={platform.name} {position} {count} disabled={streaming} {onmove} />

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
    <span class="status" class:live={status.live} class:main={isMain} title={status.title || undefined}>{status.text}</span>
  {/if}

  {#if !isMain}
    <Switch
      checked={platform.enabled}
      disabled={switchDisabled}
      label={platform.configured ? `Stream to ${platform.name}` : `Add a ${platform.name} stream key first`}
      onclick={() => send({ type: 'setEnabled', id: platform.id, enabled: !platform.enabled })}
    />
    <LockButton
      locked={platform.locked}
      name={platform.name}
      disabled={streaming}
      onclick={() => {
        if (!platform.locked && open) ontoggleopen(false);
        send({ type: 'setLocked', id: platform.id, locked: !platform.locked });
      }}
    />
  {/if}
</div>

{#if open}
  <RowForm
    onsubmit={save}
    {saving}
    {error}
    linkText="Find my key"
    onlink={() => send({ type: 'openKeyPage', id: platform.id })}
  >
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
  </RowForm>
{/if}

<style>
  .head { display: flex; align-items: center; gap: 8px; min-height: 36px; }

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
  .status.live { color: var(--red); }
  /* The main row has no lock; end its text where the other rows' lock icons end (32px slot, 15px icon). */
  .status.main { padding-right: 8px; }

  .pname:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
