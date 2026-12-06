<script lang="ts">
  import { connect, send } from './lib/bridge';
  import { FIELDS, fieldById } from './lib/fields';
  import Logo from './lib/Logo.svelte';
  import type { Command, DockState, PlatformState, TextInfo } from './lib/types';

  let dock = $state<DockState | null>(null);
  let draft = $state<TextInfo>({ title: '', category: '', description: '' });
  let problem = $state('');
  // While a field is being edited, state from OBS must not overwrite what is being typed.
  let editing = false;

  connect((state) => {
    dock = state;
    if (!editing) draft = { title: state.title, category: state.category, description: state.description };
  });

  async function run(command: Command) {
    problem = (await send(command)) ?? '';
  }

  function save() {
    editing = false;
    void run({ type: 'setInfo', ...draft });
  }

  const connected = $derived(dock?.platforms.filter((p) => p.connected) ?? []);
  const anyConnected = $derived(connected.length > 0);
  const syncing = $derived(!!dock?.platforms.some((p) => p.sync === 'syncing'));
  const added = $derived((dock?.added ?? []).map(fieldById));
  // Fields of connected platforms that aren't on the form yet.
  const options = $derived(FIELDS.filter((f) => !dock?.added.includes(f.id) && connected.some((p) => p.id === f.platform)));
  const platformName = (id: string) => dock?.platforms.find((p) => p.id === id)?.name ?? id;
  const names = $derived(
    connected.length < 2
      ? (connected[0]?.name ?? '')
      : `${connected.slice(0, -1).map((p) => p.name).join(', ')} and ${connected[connected.length - 1].name}`,
  );

  function status(p: PlatformState): string {
    if (p.sync === 'syncing') return 'Syncing…';
    if (p.sync === 'synced') return 'Synced';
    if (p.sync === 'failed') return 'Failed';
    return p.connected ? 'Connected' : '';
  }
</script>

<header>
  <span class="mark">STK</span>
  <span class="title">Stream Manager</span>
</header>

{#if dock}
  <div class="form" class:off={!anyConnected}>
    <label class="field">
      <span class="flabel">Title</span>
      <input class="input" maxlength="140" disabled={!anyConnected} bind:value={draft.title} onfocus={() => (editing = true)} onchange={save} />
    </label>
    <label class="field">
      <span class="flabel">Category</span>
      <input class="input" maxlength="100" disabled={!anyConnected} bind:value={draft.category} onfocus={() => (editing = true)} onchange={save} />
    </label>

    {#each added as field (field.id)}
      <div class="field">
        <div class="fhead">
          <span class="flabel grow">{field.label}</span>
          <span class="small">{platformName(field.platform)} only</span>
          <button type="button" class="iconbtn" aria-label="Remove {field.label}" onclick={() => run({ type: 'removeField', id: field.id })}>
            <svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M18 6 6 18" /><path d="m6 6 12 12" /></svg>
          </button>
        </div>
        <!-- The description is the only optional field so far. -->
        <textarea class="input area" rows="3" maxlength="5000" aria-label={field.label} bind:value={draft.description} onfocus={() => (editing = true)} onchange={save}></textarea>
      </div>
    {/each}
  </div>

  {#each dock.platforms as p (p.id)}
    <div class="row">
      <div class="head">
        <Logo id={p.id} muted={!p.connected} />
        <span class="name">{p.name}{#if p.account}<span class="account">{p.account}</span>{/if}</span>
        {#if p.code || p.waiting}
          <span class="small status">Waiting…</span>
        {:else if !p.connected}
          <button type="button" class="link pad" onclick={() => run({ type: 'connect', id: p.id })}>Connect</button>
        {:else}
          <span class="small status" class:failed={p.sync === 'failed'}>{status(p)}</span>
          {#if p.sync !== 'syncing'}
            <button type="button" class="link pad" aria-label="Disconnect {p.name}" onclick={() => run({ type: 'disconnect', id: p.id })}>Disconnect</button>
          {/if}
        {/if}
      </div>
      {#if p.code || p.waiting}
        <p class="hint">
          {#if p.code}
            Enter <span class="code">{p.code}</span> in the {p.name} page that opened.
          {:else}
            Finish signing in on the {p.name} page that opened.
          {/if}
          <button type="button" class="link inline" onclick={() => run({ type: 'cancelConnect', id: p.id })}>Cancel</button>
        </p>
      {/if}
      {#if p.sync === 'failed' && p.error}
        <p class="error">{p.error}</p>
      {/if}
    </div>
  {/each}

  <div class="foot">
    {#each options as field (field.id)}
      <button type="button" class="link" onclick={() => run({ type: 'addField', id: field.id })}>
        <svg viewBox="0 0 24 24" width="12" height="12" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M5 12h14" /><path d="M12 5v14" /></svg>
        Add {field.label.toLowerCase()} for {platformName(field.platform)}
      </button>
    {/each}
    {#if problem}<p class="error flush">{problem}</p>{/if}
    <div class="actions">
      <span class="small">{anyConnected ? names : 'Connect an account first'}</span>
      <button type="button" class="btn" disabled={!anyConnected || syncing} onclick={() => run({ type: 'sync' })}>{syncing ? 'Syncing…' : 'Sync'}</button>
    </div>
  </div>
{/if}

<style>
  header { height: 40px; display: flex; align-items: center; gap: 8px; padding: 0 14px; border-bottom: 1px solid var(--line); }
  .mark { background: var(--text); color: var(--mark-ink); font: 700 11px/11px var(--mono); letter-spacing: 0.04em; padding: 4px 5px; border-radius: 3px; }
  .title { font-weight: 600; }

  .form { display: flex; flex-direction: column; gap: 12px; padding: 14px; border-bottom: 1px solid var(--line); }
  .form.off { opacity: 0.4; }
  .field { display: flex; flex-direction: column; gap: 6px; }
  .flabel { font-size: 12px; line-height: 16px; font-weight: 600; color: var(--muted); }
  .grow { flex-grow: 1; }
  .fhead { display: flex; align-items: center; gap: 8px; height: 16px; }
  .small { font-size: 12px; line-height: 16px; color: var(--muted); }

  .input { width: 100%; height: 32px; padding: 0 10px; border: 1px solid var(--line-strong); border-radius: 4px; background: var(--raised); color: var(--text); font: 13px var(--font); outline: none; user-select: text; }
  .input:focus { border-color: var(--text); }
  .area { height: auto; padding: 6px 10px; line-height: 19px; resize: none; }

  .iconbtn { width: 32px; height: 32px; margin: -8px -8px -8px 0; display: grid; place-items: center; padding: 0; border: 0; border-radius: 4px; background: none; color: var(--muted); cursor: pointer; }
  .iconbtn:hover { background: var(--raised); color: var(--text); }


  .row { padding: 6px 6px 6px 14px; border-bottom: 1px solid var(--line); }
  .head { display: flex; align-items: center; gap: 8px; min-height: 36px; }
  .name { flex-grow: 1; font-weight: 600; }
  .account { margin-left: 6px; font-size: 12px; font-weight: 400; color: var(--muted); }
  .status { padding-right: 8px; white-space: nowrap; }
  .hint { margin: 0; padding: 0 8px 6px 36px; font-size: 12px; line-height: 16px; color: var(--muted); }
  .code { font-family: var(--mono); font-weight: 700; color: var(--text); letter-spacing: 0.04em; }
  .link.inline { display: inline; margin-left: 4px; text-decoration: underline; }
  .status.failed { color: var(--red); }
  .error { margin: 0; padding: 0 8px 6px 36px; font-size: 12px; line-height: 16px; color: var(--red); }
  .error.flush { padding: 0; }

  .foot { display: flex; flex-direction: column; gap: 12px; padding: 14px; }
  .foot > .link { align-self: flex-start; }
  .link { display: flex; align-items: center; gap: 4px; padding: 0; border: 0; background: none; color: var(--muted); font-size: 12px; line-height: 16px; cursor: pointer; }
  .link.pad { padding-right: 8px; }
  .link:hover { color: var(--text); }
  .actions { display: flex; align-items: center; justify-content: space-between; gap: 8px; }
  .btn { height: 32px; padding: 0 14px; border: 0; border-radius: 4px; background: var(--text); color: var(--bg); font-weight: 600; cursor: pointer; }
  .btn:hover:not(:disabled) { background: var(--text-hover); }
  .btn:disabled { opacity: 0.6; cursor: default; }

  button:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
