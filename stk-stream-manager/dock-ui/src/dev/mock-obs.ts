// Dev only: stands in for the plugin's C++ side so the dock can be built and reviewed in a browser.
// It reads commands from document.title exactly as the plugin will, so the real transport is exercised.
import { TITLE_PREFIX } from '../lib/bridge';
import { fieldById } from '../lib/fields';
import type { DockState, FieldId, Incoming, PlatformId } from '../lib/types';

class MockObs {
  private pending: ReturnType<typeof setTimeout> | undefined;
  private state: DockState = {
    title: '',
    category: '',
    description: '',
    added: [],
    platforms: [
      { id: 'twitch', name: 'Twitch', connected: false, sync: 'idle' },
      { id: 'youtube', name: 'YouTube', connected: false, sync: 'idle' },
      { id: 'kick', name: 'Kick', connected: false, sync: 'idle' },
    ],
  };

  attach() {
    new MutationObserver(() => this.onTitle(document.title)).observe(document.querySelector('title')!, {
      childList: true,
      characterData: true,
      subtree: true,
    });
  }

  private reply(message: Incoming) {
    window.stkReceive?.(message);
  }

  private push() {
    this.reply({ type: 'state', state: snapshot(this.state) });
  }

  private platform(id: PlatformId) {
    return this.state.platforms.find((p) => p.id === id)!;
  }

  private handle(command: any): string | undefined {
    switch (command.type) {
      case 'ready':
        return;
      case 'setInfo':
        for (const key of ['title', 'category', 'description'] as const)
          this.state[key] = String(command[key] ?? '');
        return;
      case 'addField': {
        const field = fieldById(command.id as FieldId);
        if (!field || !this.platform(field.platform).connected) return `Connect ${field?.platform ?? 'a platform'} first.`;
        if (!this.state.added.includes(field.id)) this.state.added.push(field.id);
        return;
      }
      case 'removeField':
        this.state.added = this.state.added.filter((id) => id !== command.id);
        return;
      case 'connect': {
        // Stands in for the browser sign-in: a code to enter, then signed in a moment later.
        const p = this.platform(command.id);
        if (p.id === 'twitch') p.code = 'WDJB-MJHT';
        else p.waiting = true;
        this.pending = setTimeout(() => {
          p.code = undefined;
          p.waiting = undefined;
          p.connected = true;
          p.account = 'streamer';
          this.push();
        }, 2500);
        return;
      }
      case 'disconnect':
        Object.assign(this.platform(command.id), { connected: false, account: undefined, sync: 'idle', error: undefined });
        return;
      case 'cancelConnect':
        clearTimeout(this.pending);
        this.platform(command.id).code = undefined;
        this.platform(command.id).waiting = undefined;
        return;
      case 'sync':
        for (const p of this.state.platforms) if (p.connected) p.sync = 'syncing';
        setTimeout(() => {
          for (const p of this.state.platforms) {
            if (!p.connected) continue;
            p.sync = p.id === 'youtube' ? 'failed' : 'synced';
            p.error = p.id === 'youtube' ? 'No live broadcast to update. Create one in YouTube Studio, then sync again.' : undefined;
          }
          this.push();
        }, 900);
        return;
      default:
        return 'Unknown command.';
    }
  }

  private onTitle(title: string) {
    if (!title.startsWith(TITLE_PREFIX)) return;
    const command = JSON.parse(title.slice(TITLE_PREFIX.length));
    setTimeout(() => {
      const error = this.handle(command);
      this.reply({ type: 'ack', seq: command.seq, ...(error ? { error } : {}) });
      this.push();
    }, 80);
  }

  seed() {}
}

// A plain copy, since the state may hold nothing but JSON.
function snapshot<T>(value: T): T {
  return JSON.parse(JSON.stringify(value));
}

export const mock = new MockObs();
