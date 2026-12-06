// What every dock page shares. Each dock's own contract with C++ is in <dock>/types.ts.

export type PlatformId = 'twitch' | 'youtube' | 'kick';

/** C++ to page, delivered through window.stkReceive. */
export type Incoming<State> = { type: 'state'; state: State } | { type: 'ack'; seq: number; error?: string };
