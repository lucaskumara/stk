<script lang="ts">
  import { untrack } from 'svelte';
  import { send } from './bridge';
  import Grip from '../lib/Grip.svelte';
  import LockButton from '../lib/LockButton.svelte';
  import Logo from '../lib/Logo.svelte';
  import RowForm from '../lib/RowForm.svelte';
  import Switch from '../lib/Switch.svelte';
  import type { ChatState } from './types';

  let {
    chat,
    open,
    position,
    count,
    ontoggleopen,
    onmove,
  }: {
    chat: ChatState;
    open: boolean;
    position: number;
    count: number;
    ontoggleopen: (open: boolean) => void;
    onmove: (toIndex: number) => void;
  } = $props();

  const HELP: Record<ChatState['id'], string> = {
    twitch: 'Your channel name, or a link to your channel.',
    youtube: 'Your @handle, or a link to your channel.',
    kick: 'Your channel name, or a link to your channel.',
  };

  let channel = $state('');
  let input = $state<HTMLInputElement>();
  let error = $state('');
  let saving = $state(false);

  // Fresh field each time the row opens. Untracked so a state push from OBS doesn't wipe typing.
  $effect(() => {
    if (!open) return;
    channel = untrack(() => chat.channel);
    error = '';
  });

  // Ready to type as soon as the row opens. (autofocus only works on page load.)
  $effect(() => {
    if (open && input) input.focus();
  });

  async function save(e: SubmitEvent) {
    e.preventDefault();
    if (!channel.trim()) {
      error = 'Enter a channel.';
      return;
    }
    saving = true;
    const problem = await send({ type: 'save', id: chat.id, channel });
    saving = false;
    if (problem) error = problem;
    else ontoggleopen(false);
  }

</script>

<div class="head">
  <Grip name={chat.name} {position} {count} {onmove} />

  <button
    type="button"
    class="pname"
    disabled={chat.locked}
    aria-expanded={open}
    title={chat.locked ? `Unlock to change ${chat.name}` : `${chat.name} channel`}
    onclick={() => ontoggleopen(!open)}
  >
    <Logo id={chat.id} muted={!chat.configured} />
    <span class="name">{chat.name}</span>
    {#if chat.configured}
      <span class="status">{chat.channel}</span>
    {/if}
  </button>

  <Switch
    checked={chat.enabled}
    disabled={!chat.configured || chat.locked}
    label={chat.configured ? `Show ${chat.name} chat` : `Add a ${chat.name} channel first`}
    onclick={() => send({ type: 'setEnabled', id: chat.id, enabled: !chat.enabled })}
  />
  <LockButton
    locked={chat.locked}
    name={chat.name}
    onclick={() => {
      if (!chat.locked && open) ontoggleopen(false);
      send({ type: 'setLocked', id: chat.id, locked: !chat.locked });
    }}
  />
</div>

{#if open}
  <RowForm
    onsubmit={save}
    {saving}
    {error}
    linkText={chat.configured ? `Open ${chat.name}` : ''}
    onlink={() => send({ type: 'openChannel', id: chat.id })}
  >
    <div class="field">
      <label class="field">
        <span class="flabel">Channel</span>
        <input type="text" spellcheck="false" autocomplete="off" bind:this={input} bind:value={channel} />
      </label>
      <p class="help">{HELP[chat.id]}</p>
    </div>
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

  .status {
    margin-left: auto;
    min-width: 0;
    overflow: hidden;
    text-overflow: ellipsis;
    font-size: 12px;
    line-height: 16px;
    color: var(--muted);
    white-space: nowrap;
  }
  .status { font-family: var(--mono); }

  .pname:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
