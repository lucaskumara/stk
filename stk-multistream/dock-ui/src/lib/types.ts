// The contract between the dock page and the plugin's C++ side. Keep it in step with the C++ bridge
// (src/multistream-dock.cpp).

export type PlatformId = 'twitch' | 'youtube' | 'kick';

export type StreamState = 'idle' | 'connecting' | 'live' | 'reconnecting' | 'error';

export interface PlatformState {
  id: PlatformId;
  name: string;
  /** The user's on/off choice. Only acted on when the platform is configured and isn't the main one. */
  enabled: boolean;
  /** A valid stream key (and server, where one is needed) is saved. Neither value ever reaches the page. */
  configured: boolean;
  /** Locked rows can't be switched or edited until unlocked. */
  locked: boolean;
  /** True when the user has to supply the server (Kick); Twitch and YouTube use a fixed one. */
  needsServer: boolean;
  state: StreamState;
  /** Error detail from the stream, already redacted by C++. */
  message: string;
  /** Live numbers for an extra output; zero unless it is live. The main row has none. */
  kbps: number;
  dropped: number;
  total: number;
}

export interface DockState {
  streaming: boolean;
  main: {
    /** The platform OBS's own Settings > Stream points at, or null for anything else. */
    platformId: PlatformId | null;
    /** What Settings > Stream is set to, for display ("Facebook Live", "Custom", ...). */
    displayName: string;
  };
  /** In the user's chosen order. */
  platforms: PlatformState[];
}

/** Page to C++. Each carries a seq that C++ answers with an ack. */
export type Command =
  | { type: 'ready' }
  | { type: 'setEnabled'; id: PlatformId; enabled: boolean }
  | { type: 'setLocked'; id: PlatformId; locked: boolean }
  | { type: 'setOrder'; order: PlatformId[] }
  /** A field left out keeps what is saved. */
  | { type: 'save'; id: PlatformId; serverUrl?: string; streamKey?: string }
  | { type: 'openKeyPage'; id: PlatformId };

/** C++ to page, delivered through window.stkReceive. */
export type Incoming = { type: 'state'; state: DockState } | { type: 'ack'; seq: number; error?: string };
