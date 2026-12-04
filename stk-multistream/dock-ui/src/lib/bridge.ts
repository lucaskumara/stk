import type { Command, DockState, Incoming } from './types';

// Page -> C++: the page sets document.title to "stk:" + JSON and the plugin reads it from the
// browser widget's titleChanged signal. That keeps the channel inside OBS: no port for other
// programs to reach. C++ -> page: the plugin runs window.stkReceive(<json>).
//
// Commands go one at a time and wait for C++'s ack, so a quick second title change can never
// overwrite one C++ hasn't read yet.

export const TITLE_PREFIX = 'stk:';
const PLAIN_TITLE = 'STK Multistream';
const ACK_TIMEOUT_MS = 5000;

type Pending = { seq: number; command: Command; resolve: (error?: string) => void };

let nextSeq = 1;
const queue: Pending[] = [];
let inFlight: Pending | null = null;
let timer: ReturnType<typeof setTimeout> | undefined;
let onState: (state: DockState) => void = () => {};

function pump() {
  if (inFlight || queue.length === 0) return;
  inFlight = queue.shift()!;
  document.title = TITLE_PREFIX + JSON.stringify({ seq: inFlight.seq, ...inFlight.command });
  timer = setTimeout(() => settle(inFlight!.seq, 'OBS did not respond. Try again.'), ACK_TIMEOUT_MS);
}

function settle(seq: number, error?: string) {
  if (!inFlight || inFlight.seq !== seq) return;
  clearTimeout(timer);
  // A save command carries the key; don't leave it sitting in the title once C++ has read it.
  document.title = PLAIN_TITLE;
  const done = inFlight;
  inFlight = null;
  done.resolve(error);
  pump();
}

/** Resolves with an error message, or undefined when C++ accepted the command. */
export function send(command: Command): Promise<string | undefined> {
  return new Promise((resolve) => {
    queue.push({ seq: nextSeq++, command, resolve });
    pump();
  });
}

export function connect(handler: (state: DockState) => void) {
  onState = handler;
  window.stkReceive = (message: Incoming) => {
    if (message.type === 'state') onState(message.state);
    else if (message.type === 'ack') settle(message.seq, message.error || undefined);
  };
  void send({ type: 'ready' });
}

declare global {
  interface Window {
    stkReceive?: (message: Incoming) => void;
  }
}
