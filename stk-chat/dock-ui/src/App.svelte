<script lang="ts">
  import { onMount, tick } from 'svelte';
  import { connect, send } from './lib/bridge';
  import ChatRow from './lib/ChatRow.svelte';
  import Logo from './lib/Logo.svelte';
  import type { ChatState, DockState, Layout, PlatformId, Slot } from './lib/types';

  const LAYOUTS: { id: Layout; label: string }[] = [
    { id: 'tabs', label: 'Tabs' },
    { id: 'stacked', label: 'Stacked' },
    { id: 'side', label: 'Side by side' },
  ];

  let dock = $state<DockState | null>(null);
  // When OBS will next check YouTube, as Date.now() time, and the countdown shown until then.
  let nextCheckAt = 0;
  let now = $state(Date.now());
  // Never 0: OBS sends the next time as soon as a check starts.
  const checkingIn = $derived(Math.max(1, Math.ceil((nextCheckAt - now) / 1000)));
  let settingsOpen = $state(false);
  let openId = $state<PlatformId | null>(null);
  let dragId = $state<PlatformId | null>(null);
  let overId = $state<PlatformId | null>(null);

  const tabs = $derived(dock?.chats.filter((c) => c.enabled) ?? []);
  const anyConfigured = $derived(!!dock?.chats.some((c) => c.configured));
  // The saved tab, or the first one when that chat has been switched off.
  const active = $derived<ChatState | null>(tabs.find((c) => c.id === dock?.active) ?? tabs[0] ?? null);
  const layout = $derived<Layout>(dock?.layout ?? 'tabs');

  const view = $derived.by(() => {
    if (!dock) return 'loading';
    if (settingsOpen) return 'settings';
    if (!anyConfigured) return 'firstRun';
    if (!active) return 'allOff';
    return 'chats';
  });
  // The chats on screen: the open tab, or every chat that is on.
  const shown = $derived(view !== 'chats' ? [] : layout === 'tabs' ? [active!] : tabs);

  // Tell OBS which tab is open when the page picked one for it.
  $effect(() => {
    if (dock && active && active.id !== dock.active) void send({ type: 'selectTab', id: active.id });
  });

  // OBS draws each chat in its own browser panel over this page, at the place of its slot element.
  // Slots are reported whenever they might have moved; unchanged reports are not sent.
  const slotEls = new Map<PlatformId, HTMLElement>();
  let sentSlots = '';
  let reportQueued = false;

  function reportSlots() {
    if (reportQueued) return;
    reportQueued = true;
    requestAnimationFrame(() => {
      reportQueued = false;
      if (!dock) return;
      const list: Slot[] = [...slotEls].map(([id, el]) => {
        const r = el.getBoundingClientRect();
        return { id, x: Math.round(r.left), y: Math.round(r.top), w: Math.round(r.width), h: Math.round(r.height) };
      });
      const json = JSON.stringify(list);
      if (json === sentSlots) return;
      sentSlots = json;
      void send({ type: 'setSlots', slots: list });
    });
  }

  const resizes = new ResizeObserver(reportSlots);

  function slot(node: HTMLElement, id: PlatformId) {
    slotEls.set(id, node);
    resizes.observe(node);
    reportSlots();
    return {
      destroy() {
        if (slotEls.get(id) === node) slotEls.delete(id);
        resizes.unobserve(node);
        reportSlots();
      },
    };
  }

  // Any change of state or view can move a slot without resizing it.
  $effect(() => {
    void [dock, view, layout, active];
    void tick().then(reportSlots);
  });

  onMount(() => {
    window.addEventListener('resize', reportSlots);
    connect((next) => {
      const yt = next.chats.find((c) => c.id === 'youtube');
      if (yt?.nextCheck != null) nextCheckAt = Date.now() + yt.nextCheck;
      dock = next;
    });
    const clock = setInterval(() => (now = Date.now()), 250);
    return () => {
      window.removeEventListener('resize', reportSlots);
      clearInterval(clock);
    };
  });

  function setLayout(next: Layout) {
    if (!dock || dock.layout === next) return;
    dock.layout = next; // right away; OBS's next state push confirms it
    void send({ type: 'setLayout', layout: next });
  }

  function toggleSettings() {
    settingsOpen = !settingsOpen;
    openId = null;
  }

  function openSettingsFor(id: PlatformId) {
    settingsOpen = true;
    openId = id;
  }

  function tabKey(e: KeyboardEvent, i: number) {
    const step = e.key === 'ArrowRight' ? 1 : e.key === 'ArrowLeft' ? -1 : 0;
    if (!step) return;
    e.preventDefault();
    const next = tabs[(i + step + tabs.length) % tabs.length];
    void send({ type: 'selectTab', id: next.id });
    document.getElementById(`tab-${next.id}`)?.focus();
  }

  function move(id: PlatformId, toIndex: number) {
    if (!dock) return;
    const order = dock.chats.map((c) => c.id).filter((o) => o !== id);
    order.splice(Math.max(0, Math.min(toIndex, order.length)), 0, id);
    // Reorder right away; OBS's next state push confirms it.
    dock.chats = order.map((o) => dock!.chats.find((c) => c.id === o)!);
    void send({ type: 'setOrder', order });
  }

  function dragEnd() {
    dragId = overId = null;
  }
</script>

{#snippet chatBody(chat: ChatState)}
  {#if chat.ready}
    <div class="slot" use:slot={chat.id}>
      {#if import.meta.env.DEV}
        <!-- Dev only: in OBS this is the platform's own chat page, in a separate browser panel. -->
        <span>{chat.name}'s chat page for {chat.channel} shows here in OBS</span>
      {/if}
    </div>
  {:else}
    <div class="empty">
      {#if chat.live === 'notFound'}
        <span class="ename">YouTube has no channel {chat.channel}</span>
        <p>Check the handle in settings.</p>
        <button type="button" class="link" onclick={() => openSettingsFor(chat.id)}>Change channel</button>
      {:else if chat.live === 'failed'}
        <span class="ename">Couldn't reach YouTube</span>
        <p class="countdown">Trying again in {checkingIn}s</p>
      {:else if chat.live === 'offline'}
        <span class="ename">{chat.channel} isn't live</span>
        <p>Chat opens here when the stream starts.</p>
        <p class="countdown">Checking again in {checkingIn}s</p>
      {:else}
        <span class="ename">Looking for {chat.channel}'s stream…</span>
      {/if}
    </div>
  {/if}
{/snippet}

{#if dock}
  <div class="dock">
    <div class="top">
      <header>
        <span class="mark">STK</span>
        <span class="title">Chat</span>
        <span class="grow"></span>
        <button
          type="button"
          class="iconbtn"
          aria-pressed={settingsOpen}
          aria-label={settingsOpen ? 'Close chat settings' : 'Chat settings'}
          title="Chat settings"
          onclick={toggleSettings}
        >
          <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <path d="M12.22 2h-.44a2 2 0 0 0-2 2v.18a2 2 0 0 1-1 1.73l-.43.25a2 2 0 0 1-2 0l-.15-.08a2 2 0 0 0-2.73.73l-.22.38a2 2 0 0 0 .73 2.73l.15.1a2 2 0 0 1 1 1.72v.51a2 2 0 0 1-1 1.74l-.15.09a2 2 0 0 0-.73 2.73l.22.38a2 2 0 0 0 2.73.73l.15-.08a2 2 0 0 1 2 0l.43.25a2 2 0 0 1 1 1.73V20a2 2 0 0 0 2 2h.44a2 2 0 0 0 2-2v-.18a2 2 0 0 1 1-1.73l.43-.25a2 2 0 0 1 2 0l.15.08a2 2 0 0 0 2.73-.73l.22-.39a2 2 0 0 0-.73-2.73l-.15-.08a2 2 0 0 1-1-1.74v-.5a2 2 0 0 1 1-1.74l.15-.09a2 2 0 0 0 .73-2.73l-.22-.38a2 2 0 0 0-2.73-.73l-.15.08a2 2 0 0 1-2 0l-.43-.25a2 2 0 0 1-1-1.73V4a2 2 0 0 0-2-2z" />
            <circle cx="12" cy="12" r="3" />
          </svg>
        </button>
      </header>

      {#if view === 'chats' && layout === 'tabs' && tabs.length > 0}
        <div class="tabs" role="tablist" aria-label="Chats">
          {#each tabs as tab, i (tab.id)}
            <button
              type="button"
              role="tab"
              id="tab-{tab.id}"
              class="tab"
              aria-selected={tab.id === active?.id}
              tabindex={tab.id === active?.id ? 0 : -1}
              onclick={() => send({ type: 'selectTab', id: tab.id })}
              onkeydown={(e) => tabKey(e, i)}
            >
              <Logo id={tab.id} bare />
              <span class="label">{tab.name} <span class="channel">– {tab.channel}</span></span>
              {#if tab.live === 'live'}<span class="dot" aria-label="live"></span>{/if}
            </button>
          {/each}
        </div>
      {/if}
    </div>

    {#if view === 'settings'}
      <div class="list" role="list">
        {#each dock.chats as chat, i (chat.id)}
          {@const open = openId === chat.id}
          <div
            class="row"
            class:dragging={dragId === chat.id}
            class:drop-target={overId === chat.id && dragId && dragId !== chat.id}
            role="listitem"
            draggable={open ? 'false' : 'true'}
            ondragstart={(e) => {
              e.dataTransfer!.effectAllowed = 'move';
              dragId = chat.id;
            }}
            ondragover={(e) => {
              if (!dragId) return;
              e.preventDefault();
              overId = chat.id;
            }}
            ondrop={(e) => {
              e.preventDefault();
              if (dragId) move(dragId, i);
              dragEnd();
            }}
            ondragend={dragEnd}
          >
            <ChatRow
              {chat}
              {open}
              position={i}
              count={dock.chats.length}
              ontoggleopen={(next) => (openId = next ? chat.id : null)}
              onmove={(to) => move(chat.id, to)}
            />
          </div>
        {/each}
      </div>
      <div class="foot">
        <span class="flabel" id="layout-label">Layout</span>
        <div class="seg" role="group" aria-labelledby="layout-label">
          {#each LAYOUTS as option (option.id)}
            <button type="button" aria-pressed={layout === option.id} onclick={() => setLayout(option.id)}>
              {option.label}
            </button>
          {/each}
        </div>
      </div>
    {:else if view === 'firstRun'}
      <div class="empty">
        <span class="ename">No chats yet</span>
        <p>Add your Twitch, YouTube or Kick channel to follow its chat here.</p>
        <button type="button" class="primary" onclick={() => (settingsOpen = true)}>Add a channel</button>
      </div>
    {:else if view === 'allOff'}
      <div class="empty">
        <span class="ename">All chats are off</span>
        <p>Turn a chat on in settings to see it here.</p>
        <button type="button" class="primary" onclick={() => (settingsOpen = true)}>Open settings</button>
      </div>
    {:else if view === 'chats' && layout === 'tabs'}
      <div class="body">{@render chatBody(shown[0])}</div>
    {:else if view === 'chats'}
      <div class="body" class:side={layout === 'side'}>
        {#each shown as chat (chat.id)}
          <section class="sec" aria-label="{chat.name} chat">
            <div class="sec-head">
              <Logo id={chat.id} bare />
              <span class="label">{chat.name} <span class="channel">– {chat.channel}</span></span>
              {#if chat.live === 'live'}<span class="dot" aria-label="live"></span>{/if}
            </div>
            {@render chatBody(chat)}
          </section>
        {/each}
      </div>
    {/if}
  </div>
{/if}

<style>
  .dock { height: 100%; display: flex; flex-direction: column; overflow: hidden; }
  .top { flex: none; }

  header {
    height: 40px;
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 0 6px 0 14px;
    border-bottom: 1px solid var(--line);
  }
  .mark {
    background: var(--text);
    color: #0d0d0e;
    font: 700 11px/11px var(--mono);
    letter-spacing: 0.04em;
    padding: 4px 5px;
    border-radius: 3px;
  }
  .title { font-weight: 600; }
  .grow { flex-grow: 1; }

  .iconbtn {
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
  .iconbtn:hover, .iconbtn[aria-pressed='true'] { color: var(--text); }
  .iconbtn:hover { background: var(--raised); }

  .tabs { display: flex; gap: 2px; padding: 0 8px; border-bottom: 1px solid var(--line); overflow-x: auto; }
  .tab {
    flex: 0 1 auto;
    min-width: 0;
    display: flex;
    align-items: center;
    gap: 6px;
    height: 36px;
    padding: 0 8px;
    border: 0;
    background: none;
    color: var(--muted);
    font-weight: 600;
    cursor: pointer;
    box-shadow: inset 0 -2px 0 transparent;
  }
  .tab:hover { color: var(--text); }
  .tab[aria-selected='true'] { flex-shrink: 0; color: var(--text); box-shadow: inset 0 -2px 0 var(--text); }
  /* Long channel names shorten rather than push tabs or heads out of the dock. */
  .label { min-width: 0; overflow: hidden; white-space: nowrap; text-overflow: ellipsis; }
  .channel { font-weight: 400; color: var(--muted); }
  .tab[aria-selected='true'] .channel, .sec-head .channel { color: inherit; }
  .dot { flex: none; width: 6px; height: 6px; border-radius: 50%; background: var(--red); }

  .list { flex-grow: 1; min-height: 0; overflow-y: auto; }
  .row { padding: 6px 6px 6px 14px; border-bottom: 1px solid var(--line); }
  .row.dragging { opacity: 0.5; }
  .row.drop-target { box-shadow: inset 0 2px 0 var(--text); }

  .empty {
    flex-grow: 1;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 6px;
    padding: 24px;
    text-align: center;
  }
  .ename { font-weight: 600; margin-top: 6px; overflow-wrap: anywhere; }
  .empty p { margin: 0; max-width: 220px; font-size: 12px; line-height: 16px; color: var(--muted); }
  .empty .countdown { margin-top: 4px; color: var(--faint); font-variant-numeric: tabular-nums; }
  .primary {
    margin-top: 10px;
    height: 32px;
    padding: 0 14px;
    border: 0;
    border-radius: 4px;
    background: var(--text);
    color: var(--bg);
    font-weight: 600;
    cursor: pointer;
  }
  .primary:hover { background: #fff; }
  .link {
    margin-top: 6px;
    padding: 0;
    border: 0;
    background: none;
    color: var(--muted);
    font-size: 12px;
    line-height: 16px;
    cursor: pointer;
  }
  .link:hover { color: var(--text); }

  .body { flex: 1; min-height: 0; display: flex; flex-direction: column; overflow: hidden; }
  .sec { flex: 1 1 0; min-height: 0; min-width: 0; display: flex; flex-direction: column; border-bottom: 1px solid var(--line); }
  .sec:last-child { border-bottom: 0; }
  .side { flex-direction: row; }
  .side .sec { border-bottom: 0; border-right: 1px solid var(--line); }
  .side .sec:last-child { border-right: 0; }
  .sec-head {
    flex: none;
    display: flex;
    align-items: center;
    gap: 8px;
    height: 30px;
    padding: 0 6px 0 14px;
    border-bottom: 1px solid var(--line);
    font-weight: 600;
  }
  .sec .empty { min-height: 0; overflow: hidden; }

  /* OBS covers this with the chat; its colour only shows while the chat page loads. */
  .slot {
    flex: 1;
    min-height: 0;
    display: grid;
    place-items: center;
    padding: 24px;
    text-align: center;
    background: #101011;
    color: var(--muted);
    font-size: 12px;
  }

  .foot { flex: none; display: flex; flex-direction: column; gap: 6px; padding: 12px 14px 14px; border-top: 1px solid var(--line); }
  .flabel { font-size: 12px; line-height: 16px; color: var(--muted); }
  .seg { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 6px; }
  .seg button {
    height: 30px;
    padding: 0 4px;
    border: 1px solid var(--line-strong);
    border-radius: 4px;
    background: var(--raised);
    color: var(--muted);
    font-weight: 600;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
    cursor: pointer;
  }
  .seg button:hover { color: var(--text); border-color: var(--track-on); }
  .seg button[aria-pressed='true'] { background: var(--text); border-color: var(--text); color: var(--bg); }

  button:focus-visible { outline: 2px solid var(--text); outline-offset: 2px; }
</style>
