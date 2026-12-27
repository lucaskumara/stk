<script lang="ts">
  import { normaliseChannel } from '../lib/overlay/config';
  import { findChannel } from '../lib/overlay/lookup';
  import { PLATFORMS, PLATFORM_NAMES, type Platform } from '../lib/overlay/messages';
  import PlatformIcon from '../lib/PlatformIcon.svelte';

  let { channels = $bindable() }: { channels: Record<Platform, string[]> } = $props();

  let platform = $state<Platform>('twitch');
  let input = $state('');
  let problem = $state('');
  let isChecking = $state(false);

  const added = $derived(PLATFORMS.flatMap((owner) => channels[owner].map((name) => ({ platform: owner, name }))));

  async function add(event: SubmitEvent) {
    event.preventDefault();
    // Held now, since the platform can be switched while the check runs.
    const target = platform;
    const channel = normaliseChannel(target, input);
    if (!channel) {
      problem = "That doesn't look like a channel name or link.";
      return;
    }
    problem = '';
    isChecking = true;
    try {
      const found = await findChannel(target, channel);
      if (!found) {
        problem = `There's no ${PLATFORM_NAMES[target]} channel called ${channel}.`;
        return;
      }
      if (!channels[target].includes(found)) channels[target] = [...channels[target], found];
      input = '';
    } catch (error) {
      problem = `Couldn't check that channel (${(error as Error).message.replace(/\.$/, '')}).`;
    } finally {
      isChecking = false;
    }
  }

  function remove(owner: Platform, name: string) {
    channels[owner] = channels[owner].filter((other) => other !== name);
  }
</script>

<form onsubmit={add}>
  <select bind:value={platform} aria-label="Platform">
    <button><selectedcontent></selectedcontent></button>
    {#each PLATFORMS as option}
      <option value={option}><PlatformIcon platform={option} size={18} /><span>{PLATFORM_NAMES[option]}</span></option>
    {/each}
  </select>
  <input bind:value={input} placeholder="Channel name or link" aria-label="Channel" aria-invalid={problem ? true : undefined} spellcheck="false" />
  <button type="submit" class="secondary" disabled={isChecking || !input.trim()}>{isChecking ? 'Checking' : 'Add'}</button>
</form>
{#if problem}<p class="problem" role="alert">{problem}</p>{/if}

{#if added.length}
  <ul>
    {#each added as channel (`${channel.platform}/${channel.name}`)}
      <li>
        <PlatformIcon platform={channel.platform} size={18} label={PLATFORM_NAMES[channel.platform]} />
        <span>{channel.name}</span>
        <button type="button" aria-label="Remove {channel.name}" onclick={() => remove(channel.platform, channel.name)}>Remove</button>
      </li>
    {/each}
  </ul>
{/if}

<style>
  form { display: flex; gap: 8px; }
  form input { flex: 1; }
  /* Only a base-select dropdown can show icons. Browsers without it keep their own, with the names alone. */
  @supports (appearance: base-select) {
    select, select::picker(select) { appearance: base-select; }
    select { display: flex; flex: none; align-items: center; gap: 8px; width: 140px; cursor: pointer; }
    form select > button { height: auto; padding: 0; background: none; color: inherit; font: inherit; }
    selectedcontent, option { display: flex; align-items: center; gap: 8px; }
    select::picker-icon { display: none; }
    select::picker(select) { margin-top: 4px; padding: 4px; background: var(--raised); border: 1px solid var(--line-strong); border-radius: 4px; color: var(--text); }
    option { padding: 8px; border-radius: 2px; cursor: pointer; }
    option:is(:hover, :focus-visible) { background: var(--line); outline: none; }
    option::checkmark { display: none; }
  }
  .problem { margin: 8px 0 0; color: var(--red); }
  ul { margin: 12px 0 0; padding: 0; list-style: none; display: flex; flex-direction: column; gap: 6px; }
  ul li { display: flex; align-items: center; gap: 10px; padding: 4px 4px 4px 12px; border: 1px solid var(--line); border-radius: 4px; }
  ul li span { flex: 1; overflow-wrap: anywhere; font: 400 13px/19px var(--mono); }
  ul li button { height: 30px; background: transparent; color: var(--muted); }
</style>
