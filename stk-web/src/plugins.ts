// The plugins the site offers. Update an entry when its plugin is released.
// A plugin with no `download` shows a disabled button.

export interface Download {
  url: string;
  /** Shown under the button, such as "4.2 MB". */
  size: string;
}

export interface Plugin {
  name: string;
  description: string;
  /** Such as "1.2.3"; null until the first release. */
  version: string | null;
  windows: Download | null;
  releaseNotes: string | null;
}

export const plugins: Plugin[] = [
  {
    name: 'STK Multistream',
    description: 'Stream to Twitch, YouTube and Kick all at the same time.',
    version: null,
    windows: null,
    releaseNotes: null,
  },
  {
    name: 'STK Chat',
    description: 'Read and interact with your Twitch, YouTube and Kick chats straight from OBS.',
    version: null,
    windows: null,
    releaseNotes: null,
  },
];

export const repoUrl = 'https://github.com/lucaskumara/stk';
