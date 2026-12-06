<script lang="ts">
  import { untrack } from 'svelte';
  import { send } from './bridge';
  import Logo from '../lib/Logo.svelte';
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
    onkeydown={moveKey}
    aria-label="Reorder {chat.name}, position {position + 1} of {count}. Use the arrow keys."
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

  <span class="slot switch-slot">
    <button
      type="button"
      role="switch"
      class="sw"
      aria-checked={chat.enabled}
      disabled={!chat.configured || chat.locked}
      aria-label={chat.configured ? `Show ${chat.name} chat` : `Add a ${chat.name} channel first`}
      onclick={() => send({ type: 'setEnabled', id: chat.id, enabled: !chat.enabled })}
    ><span class="knob"></span></button>
  </span>
  <span class="slot">
    <button
      type="button"
      class="lock"
      class:locked={chat.locked}
      aria-label="{chat.locked ? 'Unlock' : 'Lock'} {chat.name}"
      aria-pressed={chat.locked}
      title={chat.locked ? `Unlock ${chat.name}` : `Lock ${chat.name}`}
      onclick={() => {
        if (!chat.locked && open) ontoggleopen(false);
        send({ type: 'setLocked', id: chat.id, locked: !chat.locked });
      }}
    >
      <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
        <rect width="18" height="11" x="3" y="11" rx="2" ry="2" />
        <path d={chat.locked ? 'M7 11V7a5 5 0 0 1 10 0v4' : 'M7 11V7a5 5 0 0 1 9.9-1'} />
      </svg>
    </button>
  </span>
</div>

{#if open}
  <form class="form" onsubmit={save} autocomplete="off">
    <label class="field">
      <span class="flabel">Channel</span>
      <input type="text" spellcheck="false" autocomplete="off" bind:this={input} bind:value={channel} />
    </label>
    <p class="help">{HELP[chat.id]}</p>
    {#if error}<p class="error" role="alert">{error}</p>{/if}
    <div class="actions">
      {#if chat.configured}
        <button type="button" class="link" onclick={() => send({ type: 'openChannel', id: chat.id })}>
          Open {chat.name}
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
  .grip:hover { color: var(--text); background: var(--raised); }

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
  .lock:hover { background: var(--raised); color: var(--text); }
  .lock.locked { color: var(--text); }

  .form { display: flex; flex-direction: column; gap: 6px; padding: 6px 8px 8px 0; }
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
  .help, .error { margin: 0; font-size: 12px; line-height: 16px; color: var(--muted); }
  .error { color: var(--red); }

  .actions { display: flex; align-items: center; justify-content: space-between; margin-top: 6px; }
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
