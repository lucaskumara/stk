// The contract between the dock page and the plugin's C++ side. Keep it in step with
// src/chat-dock.cpp (pushState and handleCommand).

export type PlatformId = 'twitch' | 'youtube' | 'kick';

/** Only YouTube is checked: its chat belongs to a live video, so the dock must find one. */
export type LiveStatus = 'unknown' | 'checking' | 'live' | 'offline' | 'notFound' | 'failed';

export interface ChatState {
  id: PlatformId;
  name: string;
  /** The saved channel as it reads: a Twitch or Kick name, a YouTube @handle or channel id. */
  channel: string;
  configured: boolean;
  /** Shown as a tab. */
  enabled: boolean;
  /** Locked rows can't be switched or edited until unlocked. */
  locked: boolean;
  live: LiveStatus;
  /** C++ has a chat page to show for it (for YouTube: a live video was found). */
  ready: boolean;
  /** YouTube only: ms until the next live check, counted from when this state was sent. */
  nextCheck?: number;
}

export type Layout = 'tabs' | 'stacked' | 'side';

/** Where a chat panel goes, in CSS px from the page's top-left. */
export interface Slot {
  id: PlatformId;
  x: number;
  y: number;
  w: number;
  h: number;
}

export interface DockState {
  layout: Layout;
  /** The open tab (tabs layout). */
  active: PlatformId | null;
  /** In the user's chosen order. */
  chats: ChatState[];
}

/** Page to C++. Each carries a seq that C++ answers with an ack. */
export type Command =
  | { type: 'ready' }
  /** Where C++ should show each chat; chats not listed are hidden. */
  | { type: 'setSlots'; slots: Slot[] }
  | { type: 'setLayout'; layout: Layout }
  | { type: 'selectTab'; id: PlatformId }
  | { type: 'setEnabled'; id: PlatformId; enabled: boolean }
  | { type: 'setLocked'; id: PlatformId; locked: boolean }
  | { type: 'setOrder'; order: PlatformId[] }
  | { type: 'save'; id: PlatformId; channel: string }
  | { type: 'openChannel'; id: PlatformId };

/** C++ to page, delivered through window.stkReceive. */
export type Incoming = { type: 'state'; state: DockState } | { type: 'ack'; seq: number; error?: string };
