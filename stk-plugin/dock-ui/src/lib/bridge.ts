import type { Incoming } from './types';

// Page -> C++: the page sets document.title to "stk:" + JSON and the plugin reads it from the
// browser widget's titleChanged signal. That keeps the channel inside OBS: no port for other
// programs to reach. C++ -> page: the plugin runs window.stkReceive(<json>).
//
// Commands go one at a time and wait for C++'s ack, so a quick second title change can never
// overwrite one C++ hasn't read yet. Each dock page makes one bridge, typed with its own commands
// and state (see <dock>/bridge.ts).

export const TITLE_PREFIX = 'stk:';
const ACK_TIMEOUT_MS = 5000;

export function createBridge<Command extends { type: string }, State>() {
  type Pending = { seq: number; command: Command | { type: 'ready' }; resolve: (error?: string) => void };

  let nextSeq = 1;
  const queue: Pending[] = [];
  let inFlight: Pending | null = null;
  let timer: ReturnType<typeof setTimeout> | undefined;
  // The page's own title, put back once C++ has read a command: a save can carry a stream key.
  let plainTitle = '';

  function pump() {
    if (inFlight || queue.length === 0) return;
    inFlight = queue.shift()!;
    document.title = TITLE_PREFIX + JSON.stringify({ seq: inFlight.seq, ...inFlight.command });
    timer = setTimeout(() => settle(inFlight!.seq, 'OBS did not respond. Try again.'), ACK_TIMEOUT_MS);
  }

  function settle(seq: number, error?: string) {
    if (!inFlight || inFlight.seq !== seq) return;
    clearTimeout(timer);
    document.title = plainTitle;
    const done = inFlight;
    inFlight = null;
    done.resolve(error);
    pump();
  }

  function enqueue(command: Command | { type: 'ready' }): Promise<string | undefined> {
    return new Promise((resolve) => {
      queue.push({ seq: nextSeq++, command, resolve });
      pump();
    });
  }

  return {
    /** Resolves with an error message, or undefined when C++ accepted the command. */
    send: (command: Command) => enqueue(command),

    connect(onState: (state: State) => void) {
      plainTitle = document.title;
      window.stkReceive = (message: Incoming<unknown>) => {
        if (message.type === 'state') onState(message.state as State);
        else if (message.type === 'ack') settle(message.seq, message.error || undefined);
      };
      void enqueue({ type: 'ready' });
    },
  };
}

declare global {
  interface Window {
    stkReceive?: (message: Incoming<unknown>) => void;
  }
}
