<script lang="ts">
  import { FONTS, type OverlayConfig } from '../lib/overlay/config';
  import { visibleMessages, type ChatMessage } from '../lib/overlay/messages';
  import PlatformIcon from '../lib/PlatformIcon.svelte';

  // The overlay itself, at its real size. The builder's preview draws this same box.
  let { messages, config }: { messages: ChatMessage[]; config: OverlayConfig } = $props();

  let now = $state(Date.now());
  $effect(() => {
    const timer = setInterval(() => (now = Date.now()), 1000);
    return () => clearInterval(timer);
  });
  // A message can be newer than the last tick, which only delays its fade by under a second.
  const visible = $derived(visibleMessages(messages, config, now));

  const clock = new Intl.DateTimeFormat(undefined, { hour: '2-digit', minute: '2-digit' });
</script>

<div
  class="box"
  class:down={config.direction === 'down'}
  style:width="{config.width}px"
  style:height="{config.height}px"
  style:background={config.background || null}
  style:font-family={FONTS[config.font].family}
  style:font-size="{config.fontSize}px"
>
  <ul>
    {#each visible as message (`${message.platform}/${message.channel}/${message.id}`)}
      <li class:fading={config.fadeSeconds} style:animation-delay="{config.fadeSeconds - 1}s">
        {#if config.showTime}<time>{clock.format(message.at)}</time>{/if}
        {#if config.showIcons}
          <span class="platform"><PlatformIcon platform={message.platform} size="1em" label={message.platform} /></span>
        {/if}
        {#if config.showBadges}
          {#each message.badges as badge}
            {#if badge.url}<img class="badge" src={badge.url} alt={badge.label} />{:else}<span class="badge role">{badge.label}</span>{/if}
          {/each}
        {/if}
        <strong class:highlighted={message.isHighlighted} style:color={message.color || null}>{message.name}</strong>{#if !message.isHighlighted}:{/if}
        {#each message.parts as part}
          {#if 'url' in part}<img src={part.url} alt={part.emote} />{:else}{part.text}{/if}
        {/each}
      </li>
    {/each}
  </ul>
</div>

<style>
  /* Older lines slide off the far edge. */
  .box { overflow: hidden; display: flex; flex-direction: column; justify-content: flex-end; }
  .box.down { justify-content: flex-start; }
  ul {
    margin: 0;
    padding: 8px;
    list-style: none;
    display: flex;
    flex-direction: column;
    gap: 0.25em;
    line-height: 1.4;
    color: #fff;
    text-shadow: 0 0 3px #000, 0 1px 2px #000;
    overflow-wrap: anywhere;
  }
  .down ul { flex-direction: column-reverse; }
  /* Timed from arrival and over by the time the message is dropped. Removals by a moderator stay instant. */
  .fading { animation: fade-out 1s forwards; }
  @keyframes fade-out { to { opacity: 0; } }
  time { margin-right: 0.4em; font-size: 0.7em; opacity: 0.75; }
  .platform { display: inline-block; vertical-align: -0.15em; margin-right: 0.3em; line-height: 0; }
  img { height: 1.4em; vertical-align: middle; }
  img.badge { height: 1em; vertical-align: -0.12em; margin-right: 0.25em; }
  .highlighted { padding: 0 0.3em; border-radius: 1em; background: #f1f1f1; color: #0f0f0f; text-shadow: none; }
  .role { margin-right: 0.3em; padding: 0 0.3em; border: 1px solid currentColor; border-radius: 3px; font-size: 0.65em; text-transform: uppercase; }
</style>
