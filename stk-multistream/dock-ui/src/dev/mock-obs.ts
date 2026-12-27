// Dev only: stands in for the plugin's C++ side so the dock can be built and reviewed in a browser.
// It reads commands from document.title exactly as the plugin will, so the real transport is exercised.
import { TITLE_PREFIX } from '../lib/bridge';
import type { DockState, Incoming, PlatformId, PlatformState, StreamState } from '../lib/types';
import { checkServerUrl, checkStreamKey } from '../lib/validation';

export type MainChoice = PlatformId | 'other' | 'none';

const PLATFORMS: Pick<PlatformState, 'id' | 'name' | 'needsServer'>[] = [
  { id: 'twitch', name: 'Twitch', needsServer: false },
  { id: 'youtube', name: 'YouTube', needsServer: false },
  { id: 'kick', name: 'Kick', needsServer: true },
];

class MockObs {
  main: MainChoice = 'twitch';
  failing = new Set<PlatformId>();
  latencyMs = 150;
  private saved = new Map<PlatformId, { server: string; key: string }>();
  private platforms: PlatformState[] = PLATFORMS.map((p) => ({
    ...p,
    enabled: false,
    configured: false,
    locked: false,
    state: 'idle',
    message: '',
    kbps: 0,
    dropped: 0,
    total: 0,
  }));
  private streaming = false;
  private timers: ReturnType<typeof setTimeout>[] = [];
  listeners = new Set<() => void>();

  attach() {
    new MutationObserver(() => this.onTitle(document.title)).observe(document.querySelector('title')!, {
      childList: true,
      characterData: true,
      subtree: true,
    });
  }

  /** Start from a mid-setup dock: YouTube ready, Kick not set up. */
  seed() {
    this.saved.set('youtube', { server: '', key: 'live_xxxx' });
    Object.assign(this.find('youtube'), { configured: true, enabled: true });
  }

  get isStreaming() {
    return this.streaming;
  }

  private find(id: PlatformId) {
    return this.platforms.find((p) => p.id === id)!;
  }

  private deliver(message: Incoming) {
    setTimeout(() => window.stkReceive?.(structuredClone(message)), this.latencyMs);
  }

  private snapshot(): DockState {
    const named = PLATFORMS.find((p) => p.id === this.main);
    return {
      streaming: this.streaming,
      main: {
        platformId: named ? named.id : null,
        displayName: named ? named.name : this.main === 'other' ? 'Facebook Live' : '',
      },
      platforms: this.platforms,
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

  private handle(command: any): string | undefined {
    if (command.type === 'ready') return;
    if (command.type === 'setOrder') {
      this.platforms = command.order.map((id: PlatformId) => this.find(id));
      return;
    }
    const p = this.find(command.id);
    switch (command.type) {
      case 'setEnabled':
        if (!p.configured) return 'Add a stream key first.';
        if (p.locked) return 'Unlock it first.';
        p.enabled = command.enabled;
        this.applyToStream(p);
        return;
      case 'setLocked':
        p.locked = command.locked;
        return;
      case 'save': {
        if (p.locked) return 'Unlock it first.';
        const old = this.saved.get(p.id) ?? { server: '', key: '' };
        const next = { server: command.serverUrl ?? old.server, key: command.streamKey ?? old.key };
        const problem = checkStreamKey(next.key) || (p.needsServer ? checkServerUrl(next.server) : '');
        if (problem) return problem;
        if (!p.configured) p.enabled = !this.streaming;
        this.saved.set(p.id, next);
        p.configured = true;
        this.applyToStream(p);
        return;
      }
      case 'openKeyPage':
        console.info(`[mock] would open ${p.name}'s stream key page in the default browser`);
        return;
    }
  }

  private isMain(p: PlatformState) {
    return p.id === this.main;
  }

  private setState(p: PlatformState, state: StreamState, message = '') {
    p.state = state;
    p.message = message;
    // Fixed sample numbers so the live row's stats show in dev.
    Object.assign(p, state === 'live' ? { kbps: 6000, dropped: 12, total: 3000 } : { kbps: 0, dropped: 0, total: 0 });
    this.push();
  }

  private applyToStream(p: PlatformState) {
    if (!this.streaming) return;
    Object.assign(p, { state: 'idle', message: '', kbps: 0, dropped: 0, total: 0 });
    if (!p.enabled || !p.configured) return;
    p.state = 'connecting';
    this.later(900, () => this.setState(p, this.failing.has(p.id) ? 'error' : 'live'));
  }

  private later(ms: number, fn: () => void) {
    this.timers.push(setTimeout(fn, ms));
  }

  startStreaming() {
    if (this.streaming) return;
    this.streaming = true;
    const going = this.platforms.filter((p) => this.isMain(p) || (p.enabled && p.configured));
    going.forEach((p) => (p.state = 'connecting'));
    this.push();
    going.forEach((p, i) =>
      this.later(900 + i * 500, () => {
        if (this.failing.has(p.id) && !this.isMain(p))
          this.setState(p, 'error', 'Could not connect to the server. Check the stream key and server URL.');
        else this.setState(p, 'live');
      }),
    );
  }

  stopStreaming() {
    this.timers.forEach(clearTimeout);
    this.timers = [];
    this.streaming = false;
    this.platforms.forEach((p) => Object.assign(p, { state: 'idle', message: '', kbps: 0, dropped: 0, total: 0 }));
    this.push();
  }

  dropConnection(id: PlatformId) {
    const p = this.find(id);
    if (p.state !== 'live') return;
    this.setState(p, 'reconnecting');
    this.later(2500, () => this.setState(p, 'live'));
  }

  setMain(choice: MainChoice) {
    this.main = choice;
    this.push();
  }
}

export const mock = new MockObs();
