<script lang="ts">
  import { parseConfig } from '../lib/overlay/config';
  import { connectChannels } from '../lib/overlay/connect';
  import { applyEvent, type ChatMessage } from '../lib/overlay/messages';
  import ChatBox from './ChatBox.svelte';

  const config = parseConfig(location.search);
  const hasChannel = Object.values(config.channels).some((names) => names.length > 0);
  let messages = $state.raw<ChatMessage[]>([]);
  let problem = $state(hasChannel ? '' : 'This link has no channel. Make a new one on the overlays page.');

  connectChannels(config.channels, {
    receive: (event, channel) => (messages = applyEvent(messages, event, channel)),
    report: (reason) => (problem = reason),
    // OBS closes the whole page, so nothing here ever disconnects.
    signal: new AbortController().signal,
  });
</script>

<ChatBox {messages} {config} />
{#if problem}<p role="alert">{problem}</p>{/if}

<style>
  p { position: fixed; inset: 0 0 auto; margin: 0; padding: 8px; color: #fff; background: #a11; }
</style>
