// The contract between the dock page and the plugin's C++ side. Keep it in step with
// src/manager-dock.cpp (pushState and handleCommand) and src/manager-fields.hpp.

export type PlatformId = 'twitch' | 'youtube' | 'kick';

/** Optional stream info a platform can take, on top of the title and category every platform takes. */
export type FieldId = 'description';

export type SyncStatus = 'idle' | 'syncing' | 'synced' | 'failed';

export interface PlatformState {
  id: PlatformId;
  name: string;
  /** An account is signed in and its token saved. */
  connected: boolean;
  sync: SyncStatus;
  /** The signed-in account's name. */
  account?: string;
  /** Signing in: waiting for the user to finish in the browser. */
  waiting?: boolean;
  /** While signing in to Twitch: the code to enter on its site. */
  code?: string;
  /** One sentence on what went wrong and what to do, when sync is 'failed'. */
  error?: string;
}

/** The text fields the page edits. */
export interface TextInfo {
  title: string;
  category: string;
  description: string;
}

export interface DockState extends TextInfo {
  /** Optional fields the user has added, in the order added. */
  added: FieldId[];
  platforms: PlatformState[];
}

/** Page to C++. Each carries a seq that C++ answers with an ack. */
export type Command =
  | { type: 'ready' }
  | ({ type: 'setInfo' } & TextInfo)
  | { type: 'addField'; id: FieldId }
  | { type: 'removeField'; id: FieldId }
  | { type: 'connect'; id: PlatformId }
  | { type: 'cancelConnect'; id: PlatformId }
  | { type: 'disconnect'; id: PlatformId }
  | { type: 'sync' };

/** C++ to page, delivered through window.stkReceive. */
export type Incoming = { type: 'state'; state: DockState } | { type: 'ack'; seq: number; error?: string };
