<script lang="ts">
  import { FADE_PRESETS, FONTS, FONT_SIZE, HEIGHT, WIDTH, draggedSize, hasDefaultSettings, parseConfig, resetSettings, restoreSettings, toQuery, type OverlayConfig } from '../lib/overlay/config';
  import { connectChannels } from '../lib/overlay/connect';
  import { applyEvent, type ChatMessage } from '../lib/overlay/messages';
  import { CHAT_SPEEDS, sampleDelayMs, sampleMessage } from '../lib/overlay/samples';
  import SiteHeader from '../lib/SiteHeader.svelte';
  import SiteFooter from '../lib/SiteFooter.svelte';
  import ChannelList from './ChannelList.svelte';
  import ChatBox from './ChatBox.svelte';

  const PREVIEW_MAX_HEIGHT = 640;
  const DEFAULT_PICKED_BACKGROUND = '#141415';
  const COPIED_SHOWN_MS = 2000;

  let draft = $state<OverlayConfig>(parseConfig(''));
  // Round-tripping the draft clamps half-typed numbers exactly as the overlay will.
  const config = $derived(parseConfig(toQuery(draft)));
  const hasChannel = $derived(Object.values(config.channels).some((names) => names.length > 0));
  const link = $derived(hasChannel ? new URL(`chat/?${toQuery(config)}`, location.href).href : '');

  // Kept apart from the draft, so unticking Transparent brings the color back.
  let pickedBackground = $state(DEFAULT_PICKED_BACKGROUND);

  let paneWidth = $state(0);
  const scale = $derived(Math.min(1, paneWidth / config.width, PREVIEW_MAX_HEIGHT / config.height));

  let drag: { x: number; y: number; width: number; height: number; scale: number } | null = null;

  function startResize(event: PointerEvent & { currentTarget: HTMLElement }) {
    event.currentTarget.setPointerCapture(event.pointerId);
    drag = { x: event.clientX, y: event.clientY, width: config.width, height: config.height, scale };
  }

  function resize(event: PointerEvent) {
    if (!drag) return;
    Object.assign(draft, draggedSize(drag, { x: event.clientX - drag.x, y: event.clientY - drag.y }, drag.scale));
  }

  let wantsLive = $state(false);
  const showsLive = $derived(wantsLive && hasChannel);
  let visibility = $state<DocumentVisibilityState>('visible');
  // Live YouTube chat spends the quota every overlay shares, so it pauses while nobody can see it.
  const isLive = $derived(showsLive && visibility === 'visible');
  let liveMessages = $state.raw<ChatMessage[]>([]);
  let liveProblem = $state('');
  // As text, so only a change of channels reconnects, not one of appearance.
  const channelsJson = $derived(JSON.stringify(config.channels));
  $effect(() => {
    if (!isLive) return;
    const connection = new AbortController();
    liveMessages = [];
    liveProblem = '';
    connectChannels(JSON.parse(channelsJson), {
      receive: (event, channel) => (liveMessages = applyEvent(liveMessages, event, channel)),
      report: (problem) => (liveProblem = problem),
      signal: connection.signal,
    });
    return () => connection.abort();
  });

  let samples = $state.raw<ChatMessage[]>([]);
  // Only steers the preview, so it isn't part of the link.
  let speed = $state(1);
  // Outside the effect, so a restart for a new speed doesn't reuse message ids.
  let count = 0;
  $effect(() => {
    if (showsLive) return;
    const pace = CHAT_SPEEDS[speed];
    let timer: ReturnType<typeof setTimeout>;
    function chatter() {
      samples = applyEvent(samples, { type: 'message', message: sampleMessage(count++) }, 'preview');
      timer = setTimeout(chatter, sampleDelayMs(pace));
    }
    // Started from a timer, so the effect doesn't track the messages.
    timer = setTimeout(chatter);
    return () => clearTimeout(timer);
  });

  let copyOutcome = $state<'copied' | 'failed' | null>(null);
  // A changed link makes an earlier outcome untrue.
  $effect(() => {
    link;
    copyOutcome = null;
  });
  $effect(() => {
    if (copyOutcome !== 'copied') return;
    const timer = setTimeout(() => (copyOutcome = null), COPIED_SHOWN_MS);
    return () => clearTimeout(timer);
  });

  async function copy() {
    try {
      await navigator.clipboard.writeText(link);
      copyOutcome = 'copied';
    } catch {
      copyOutcome = 'failed';
    }
  }

  let beforeReset = $state.raw<{ settings: OverlayConfig; pickedBackground: string } | null>(null);
  // Changing a setting after a reset withdraws the offer, so Undo never throws that change away.
  const undoable = $derived(hasDefaultSettings(config) ? beforeReset : null);

  function reset() {
    // A second press must not replace the settings Undo would bring back.
    if (!hasDefaultSettings(config)) beforeReset = { settings: config, pickedBackground };
    draft = resetSettings(draft);
    pickedBackground = DEFAULT_PICKED_BACKGROUND;
  }

  function undoReset() {
    if (!beforeReset) return;
    draft = restoreSettings(beforeReset.settings, draft);
    pickedBackground = beforeReset.pickedBackground;
    beforeReset = null;
  }

  function stepFontSize(direction: 1 | -1) {
    const next = draft.fontSize + direction * FONT_SIZE.step;
    draft.fontSize = Math.min(FONT_SIZE.max, Math.max(FONT_SIZE.min, next));
  }
</script>

<svelte:document bind:visibilityState={visibility} />

<SiteHeader home="../" />

<main class="column">
  <h1>Chat Overlay</h1>
  <p class="intro">Show your Twitch, YouTube and Kick chat on stream. Set it up, then add the link to OBS as a Browser source.</p>

  <div class="builder">
    <section class="preview" aria-label="Preview" bind:clientWidth={paneWidth}>
      <div class="link">
        <input readonly value={link} placeholder="Add a channel to get a link" aria-label="Overlay link" onfocus={(event) => event.currentTarget.select()} />
        <button type="button" aria-live="polite" onclick={copy} disabled={!link}>{copyOutcome === 'copied' ? 'Copied' : 'Copy link'}</button>
      </div>
      {#if copyOutcome === 'failed'}<p class="copy-problem" role="alert">Couldn't copy. Select the link and copy it by hand.</p>{/if}
      <div class="frame" style:width="{config.width * scale}px" style:height="{config.height * scale}px">
        <div class="scaled" style:transform="scale({scale})">
          <ChatBox messages={showsLive ? liveMessages : samples} {config} />
        </div>
        <!-- For the mouse and touch; the Width and Height fields do the same from the keyboard. -->
        <div class="corner" role="presentation" title="Drag to resize" onpointerdown={startResize} onpointermove={resize} onlostpointercapture={() => (drag = null)}></div>
      </div>
      <p class="intro">Size in OBS: {config.width} × {config.height}{scale < 1 ? `, shown at ${Math.round(scale * 100)}%` : ''}</p>
      <div class="controls">
        <div class="choices" role="group" aria-label="Preview chat">
          <button type="button" aria-pressed={!showsLive} onclick={() => (wantsLive = false)}>Sample</button>
          <button type="button" aria-pressed={showsLive} onclick={() => (wantsLive = true)} disabled={!hasChannel} title={hasChannel ? null : 'Add a channel first'}>Live</button>
        </div>
        <!-- Hidden rather than removed, so nothing moves when switching to Live. -->
        <div class="speed" class:unused={showsLive}>
          <span aria-hidden="true">{CHAT_SPEEDS[0].label}</span>
          <input type="range" bind:value={speed} min="0" max={CHAT_SPEEDS.length - 1} step="1" list="chat-speeds" aria-label="Sample chat speed" aria-valuetext={CHAT_SPEEDS[speed].label} title="Chat speed: {CHAT_SPEEDS[speed].label}" />
          <datalist id="chat-speeds">
            {#each CHAT_SPEEDS as _, notch}<option value={notch}></option>{/each}
          </datalist>
          <span aria-hidden="true">{CHAT_SPEEDS[CHAT_SPEEDS.length - 1].label}</span>
        </div>
      </div>
      {#if showsLive && liveProblem}<p role="alert">{liveProblem}</p>{/if}
    </section>

    <section aria-label="Options">
      <h2>Channels</h2>
      <ChannelList bind:channels={draft.channels} />

      <h2>Appearance</h2>
      <div class="fields">
        <!-- Leaving a field shows the size the overlay really uses, when what was typed is outside the limits. -->
        <label>
          Width
          <input type="number" bind:value={draft.width} min={WIDTH.min} max={WIDTH.max} onchange={() => (draft.width = config.width)} />
          <span class="help">{WIDTH.min} to {WIDTH.max}</span>
        </label>
        <label>
          Height
          <input type="number" bind:value={draft.height} min={HEIGHT.min} max={HEIGHT.max} onchange={() => (draft.height = config.height)} />
          <span class="help">{HEIGHT.min} to {HEIGHT.max}</span>
        </label>

        <div class="field" role="group" aria-label="Text size">
          Text size
          <div class="stepper">
            <button type="button" class="secondary" aria-label="Smaller text" onclick={() => stepFontSize(-1)} disabled={draft.fontSize <= FONT_SIZE.min}>−</button>
            <output>{draft.fontSize}px</output>
            <button type="button" class="secondary" aria-label="Larger text" onclick={() => stepFontSize(1)} disabled={draft.fontSize >= FONT_SIZE.max}>+</button>
          </div>
        </div>
        <label>
          Font
          <select bind:value={draft.font}>
            {#each Object.entries(FONTS) as [key, font]}<option value={key}>{font.label}</option>{/each}
          </select>
        </label>

        <label>
          New messages
          <select bind:value={draft.direction}>
            <option value="up">Bottom</option>
            <option value="down">Top</option>
          </select>
        </label>
        <div class="field">
          Background
          <div class="background">
            <input type="color" bind:value={pickedBackground} oninput={() => (draft.background = pickedBackground)} disabled={!draft.background} aria-label="Background color" />
            <label class="check">
              <input type="checkbox" checked={!draft.background} onchange={(event) => (draft.background = event.currentTarget.checked ? '' : pickedBackground)} />
              Transparent
            </label>
          </div>
        </div>

        <div class="field wide" role="group" aria-label="Hide messages after">
          Hide messages after
          <div class="choices sliding" style:--count={FADE_PRESETS.length} style:--position={FADE_PRESETS.indexOf(draft.fadeSeconds)}>
            {#each FADE_PRESETS as seconds}
              <button type="button" aria-pressed={draft.fadeSeconds === seconds} onclick={() => (draft.fadeSeconds = seconds)}>{seconds ? `${seconds}s` : 'Never'}</button>
            {/each}
          </div>
        </div>
      </div>

      <h2>Messages</h2>
      <label class="check"><input type="checkbox" bind:checked={draft.showIcons} /> Show platform icon</label>
      <label class="check"><input type="checkbox" bind:checked={draft.showBadges} /> Show chat badges</label>
      <label class="check"><input type="checkbox" bind:checked={draft.showTime} /> Show timestamp</label>
      <label class="check"><input type="checkbox" bind:checked={draft.hideBots} /> Hide bot messages</label>

      <div class="resetting">
        <button type="button" class="secondary" onclick={reset}>Reset settings</button>
        <span class="help" role="status">{undoable ? 'Settings are back to the defaults.' : 'Keeps your channels.'}</span>
        {#if undoable}<button type="button" class="undo" onclick={undoReset}>Undo</button>{/if}
      </div>
    </section>
  </div>
</main>

<SiteFooter home="../" />

<style>
  :global(:root) { --column: 1100px; }
  main { padding-top: 56px; padding-bottom: 96px; }
  h1 { margin: 0 0 16px; font-size: 32px; line-height: 40px; font-weight: 600; letter-spacing: -0.01em; }
  h2 { margin: 32px 0 12px; font-size: 18px; line-height: 26px; font-weight: 600; }
  h2:first-child { margin-top: 0; }
  .intro { color: var(--muted); }
  .builder { position: relative; display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 32px 72px; margin-top: 32px; }
  /* Equal columns, so this line is the center of the page. */
  .builder::before { content: ''; position: absolute; inset: 0 auto 0 calc(50% - 0.5px); width: 1px; background: var(--line); }
  .preview { align-self: start; position: sticky; top: 16px; }
  @media (max-width: 800px) {
    .builder { grid-template-columns: minmax(0, 1fr); }
    .builder::before { display: none; }
    .preview { position: static; }
  }
  /* A checkerboard stands for transparent. */
  .frame { position: relative; margin: 0 auto; overflow: hidden; outline: 1px solid var(--line); background: repeating-conic-gradient(#222 0 25%, #2c2c2c 0 50%) 0 0 / 24px 24px; }
  .scaled { transform-origin: top left; }
  .corner { position: absolute; right: 0; bottom: 0; width: 24px; height: 24px; cursor: nwse-resize; touch-action: none; background: repeating-linear-gradient(135deg, transparent 0 3px, var(--muted) 3px 4px) bottom 3px right 3px / 12px 12px no-repeat; clip-path: polygon(100% 0, 100% 100%, 0 100%); }
  .corner:hover { filter: brightness(1.6); }
  .preview > p { margin: 8px 0 0; text-align: center; font: 400 13px var(--mono); }

  .controls { display: flex; flex-direction: column; align-items: center; gap: 8px; margin-top: 12px; }
  .speed { display: flex; align-items: center; gap: 10px; color: var(--muted); font-size: 12px; }
  .speed input { width: 120px; height: 24px; }
  .unused { visibility: hidden; }
  .choices { display: flex; padding: 2px; background: var(--raised); border-radius: 4px; }
  .choices button { height: 26px; padding: 0 12px; border-radius: 3px; font-size: 13px; }
  .choices button[aria-pressed='true'] { background: var(--selected); color: var(--text); box-shadow: inset 0 0 0 1px var(--line-strong); }
  .choices button[aria-pressed='false'] { background: none; color: var(--muted); }
  .fields { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 16px; }
  label, .field { display: flex; flex-direction: column; gap: 6px; color: var(--muted); font-size: 13px; line-height: 19px; font-weight: 600; }
  .wide { grid-column: 1 / -1; }
  .sliding { position: relative; }
  /* One highlight behind equal-width buttons, so it can slide from one to the next. */
  .sliding::before { content: ''; position: absolute; inset: 2px auto 2px 2px; width: calc((100% - 4px) / var(--count)); border-radius: 3px; background: var(--selected); box-shadow: inset 0 0 0 1px var(--line-strong); transform: translateX(calc(var(--position) * 100%)); transition: transform 180ms ease-out; }
  .choices.sliding button { position: relative; flex: 1; height: 38px; padding: 0; background: none; box-shadow: none; transition: color 180ms ease-out; }
  @media (prefers-reduced-motion: reduce) {
    .sliding::before, .choices.sliding button { transition: none; }
  }
  .check { flex-direction: row; align-items: center; gap: 10px; min-height: 32px; color: var(--text); font: 400 15px/24px var(--font); }
  .stepper { display: flex; align-items: center; gap: 8px; }
  .stepper button { width: 44px; font-size: 20px; }
  .stepper output { flex: 1; text-align: center; color: var(--text); font: 400 13px var(--mono); }
  .background, .background .check { display: flex; align-items: center; gap: 8px; }
  @media (max-width: 380px) {
    .fields { column-gap: 8px; }
    .background, .background .check { gap: 4px; }
  }
  .resetting { display: flex; flex-wrap: wrap; align-items: center; gap: 12px; margin-top: 32px; }

  /* Global under <main>, so the channel list's controls match. */
  main :global(:is(input, select, button)) { height: 44px; min-width: 0; font: inherit; color: var(--text); accent-color: var(--track-on); }
  main :global(:is(input:not([type='range'], [type='checkbox']), select)) { background-color: var(--raised); border: 1px solid var(--line-strong); border-radius: 4px; }
  main :global(input:not([type='range'], [type='checkbox'])) { padding: 0 12px; font: 400 13px/19px var(--mono); }
  main :global(input[aria-invalid='true']) { border-color: var(--red); }
  main :global(input::placeholder) { color: var(--muted); opacity: 1; }
  /* The browser's own arrow sits against the edge, so every dropdown gets this one, as far in as its text. */
  main :global(select) { padding: 0 32px 0 12px; font: 400 15px/24px var(--font); background: url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='%239a968f' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'%3E%3Cpath d='m6 9 6 6 6-6'/%3E%3C/svg%3E") right 12px center / 12px no-repeat; }
  /* Without specificity, so the channel list's dropdown can choose base-select. */
  :global(:where(main select)) { appearance: none; }
  main :global(input[type='color']) { flex: none; padding: 4px; width: 44px; cursor: pointer; }
  /* A slash in place of the color, which isn't used while the background is transparent. */
  main :global(input[type='color']:disabled) { background: linear-gradient(to bottom right, transparent calc(50% - 1px), var(--muted) calc(50% - 1px) calc(50% + 1px), transparent calc(50% + 1px)) var(--raised); cursor: not-allowed; }
  main :global(input[type='color']:disabled::-webkit-color-swatch) { visibility: hidden; }
  main :global(input[type='color']:disabled::-moz-color-swatch) { visibility: hidden; }
  main :global(input[type='checkbox']) { width: 18px; height: 18px; margin: 0; }
  main :global(button) { padding: 0 16px; border: 0; border-radius: 4px; background: var(--text); color: var(--bg); font: 600 14px var(--font); cursor: pointer; }
  main :global(button:disabled) { opacity: 0.6; cursor: not-allowed; }
  main :global(:is(input, select, button):focus-visible) { outline: 2px solid var(--text); outline-offset: 2px; }
  /* Every button but Copy link, the page's one main action. */
  main :global(button.secondary) { border: 1px solid var(--line-strong); background: var(--raised); color: var(--text); }
  main :global(button.secondary:hover:not(:disabled)) { background: var(--selected); }
  main .undo { height: auto; padding: 0; background: none; color: var(--text); font: 400 13px/19px var(--font); text-decoration: underline; text-underline-offset: 2px; }

  /* A slim strip in the docks' sizes. Its width is its own, so resizing the preview leaves it alone. */
  .link { display: flex; gap: 8px; width: 400px; max-width: 100%; margin: 0 auto 12px; }
  main .link input { flex: 1; height: 32px; padding: 0 8px; }
  main .link button { flex: none; width: 80px; height: 32px; padding: 0; font-size: 13px; }
  .preview > .copy-problem { margin: 0 0 12px; color: var(--red); font: 400 13px/19px var(--font); }
  /* Full size where fingers use it. */
  @media (max-width: 800px) {
    main .link input, main .link button { height: 44px; }
  }
</style>
