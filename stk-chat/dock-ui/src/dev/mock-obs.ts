// Dev only: stands in for the plugin's C++ side so the dock can be built and reviewed in a browser.
// It reads commands from document.title exactly as the plugin will, so the real transport is exercised.
import { TITLE_PREFIX } from '../lib/bridge';
import type { ChatState, DockState, Incoming, Layout, LiveStatus, PlatformId, Slot } from '../lib/types';

const PLATFORMS: Pick<ChatState, 'id' | 'name'>[] = [
  { id: 'twitch', name: 'Twitch' },
  { id: 'youtube', name: 'YouTube' },
  { id: 'kick', name: 'Kick' },
];

// Loose versions of the checks in src/chat-platforms.hpp, enough to try the error path.
function normalise(id: PlatformId, input: string): { channel?: string; problem?: string } {
  let value = input.trim().replace(/^(https?:\/\/)?(www\.|m\.)?/i, '');
  if (!value) return { problem: 'Enter a channel.' };
  if (id === 'youtube') {
    value = value.replace(/^youtube\.com\//i, '');
    const m = /^@?([A-Za-z0-9._-]{3,30})$/.exec(value);
    return m ? { channel: '@' + m[1] } : { problem: 'Use your @handle or a link to your channel.' };
  }
  value = value.replace(/^(twitch\.tv|kick\.com)\//i, '').split(/[/?]/)[0];
  return /^[A-Za-z0-9_-]{3,25}$/.test(value)
    ? { channel: value }
    : { problem: `${id === 'twitch' ? 'Twitch' : 'Kick'} channel names are 3 to 25 letters, numbers or underscores.` };
}

class MockObs {
  latencyMs = 120;
  /** What the next YouTube check finds. */
  youtubeResult: LiveStatus = 'offline';
  /** Where OBS would show each chat, as the page last reported. */
  slots: Slot[] = [];
  layout: Layout = 'tabs';
  private chats: ChatState[] = PLATFORMS.map((p) => ({
    ...p,
    channel: '',
    configured: false,
    enabled: false,
    locked: false,
    live: 'unknown',
    ready: false,
  }));
  private active: PlatformId | null = null;
  listeners = new Set<() => void>();
  /** Like the plugin: YouTube is checked every 10 s, on a fixed beat. */
  private nextCheckAt = Date.now() + 10_000;
  private loop = setInterval(() => {
    this.nextCheckAt = Date.now() + 10_000;
    const yt = this.find('youtube');
    if (yt.configured && yt.enabled && yt.live !== 'live') this.checkYouTube();
  }, 10_000);

  attach() {
    new MutationObserver(() => this.onTitle(document.title)).observe(document.querySelector('title')!, {
      childList: true,
      characterData: true,
      subtree: true,
    });
  }

  /** All three set up, YouTube not live. */
  seed() {
    Object.assign(this.find('twitch'), { channel: 'Excorpse', configured: true, enabled: true, ready: true });
    Object.assign(this.find('youtube'), { channel: '@Excorpse', configured: true, enabled: true, live: 'offline' });
    Object.assign(this.find('kick'), { channel: 'excorpse', configured: true, enabled: true, ready: true });
    this.active = 'twitch';
  }

  reset() {
    this.chats.forEach((c) => Object.assign(c, { channel: '', configured: false, enabled: false, live: 'unknown', ready: false }));
    this.active = null;
    this.push();
  }

  private find(id: PlatformId) {
    return this.chats.find((c) => c.id === id)!;
  }

  private deliver(message: Incoming) {
    setTimeout(() => window.stkReceive?.(structuredClone(message)), this.latencyMs);
  }

  private snapshot(): DockState {
    const nextCheck = Math.max(0, this.nextCheckAt - Date.now());
    return {
      layout: this.layout,
      active: this.active,
      chats: this.chats.map((c) => (c.id === 'youtube' ? { ...c, nextCheck } : c)),
    };
  }

  push() {
    this.deliver({ type: 'state', state: this.snapshot() });
    this.listeners.forEach((l) => l());
  }

  private onTitle(title: string) {
    if (!title.startsWith(TITLE_PREFIX)) return;
    const { seq, ...command } = JSON.parse(title.slice(TITLE_PREFIX.length));
    const error = this.handle(command);
    this.deliver({ type: 'ack', seq, error });
    this.push();
  }

  /** Runs the YouTube check now, with `youtubeResult` as the answer. */
  checkYouTube() {
    const yt = this.find('youtube');
    if (!yt.configured || !yt.enabled) return;
    // Only a first check shows "Looking for…"; a re-check keeps what is on screen.
    if (yt.live === 'unknown') {
      yt.live = 'checking';
      this.push();
    }
    setTimeout(() => {
      yt.live = this.youtubeResult;
      yt.ready = yt.live === 'live';
      this.push();
    }, 800);
  }

  private handle(command: any): string | undefined {
    if (command.type === 'ready') return;
    if (command.type === 'setSlots') {
      this.slots = command.slots;
      return;
    }
    if (command.type === 'setLayout') {
      if (!['tabs', 'stacked', 'side'].includes(command.layout)) return 'Unknown layout.';
      this.layout = command.layout;
      return;
    }
    if (command.type === 'setOrder') {
      this.chats = command.order.map((id: PlatformId) => this.find(id));
      return;
    }
    const c = this.find(command.id);
    switch (command.type) {
      case 'selectTab':
        this.active = c.id;
        return;
      case 'setLocked':
        c.locked = command.locked;
        return;
      case 'setEnabled':
        if (c.locked) return `Unlock ${c.name} first.`;
        if (!c.configured) return 'Add a channel first.';
        c.enabled = command.enabled;
        c.ready = c.enabled && (c.id !== 'youtube' || c.live === 'live');
        if (c.enabled && c.id === 'youtube') this.checkYouTube();
        return;
      case 'save': {
        if (c.locked) return `Unlock ${c.name} first.`;
        const { channel, problem } = normalise(c.id, command.channel);
        if (problem) return problem;
        if (!c.configured) {
          c.enabled = true;
          if (!this.active || !this.find(this.active).enabled) this.active = c.id;
        }
        Object.assign(c, { channel, configured: true });
        c.ready = c.enabled && c.id !== 'youtube';
        if (c.id === 'youtube') this.checkYouTube();
        return;
      }
      case 'openChannel':
        console.info(`[mock] would open ${c.name}'s channel page in the default browser`);
        return;
    }
    return 'Unknown command.';
  }
}

export const mock = new MockObs();
