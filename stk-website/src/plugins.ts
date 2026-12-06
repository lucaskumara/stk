import { releases } from 'virtual:releases';

// The plugins the site offers. Each one's download is the zip on its newest GitHub Release,
// found by tag prefix (`stk-v1.2.3`).

export interface Plugin {
  name: string;
  description: string;
  latest: {
    version: string;
    notesUrl: string;
    download: { url: string; size: string } | null;
  } | null;
}

const catalogue = [
  {
    name: 'STK',
    description:
      'Stream to Twitch, YouTube and Kick at the same time, follow all three chats in one dock, and set your title and category once for every platform.',
    tagPrefix: 'stk-v',
  },
];

function formatSize(bytes: number): string {
  const mb = bytes / (1024 * 1024);
  return mb >= 1 ? `${mb.toFixed(1)} MB` : `${Math.max(1, Math.round(bytes / 1024))} KB`;
}

// GitHub lists releases newest first, so the first match is the latest.
export const plugins: Plugin[] = catalogue.map(({ tagPrefix, ...plugin }) => {
  const release = releases.find((r) => r.tag.startsWith(tagPrefix));
  return {
    ...plugin,
    latest: release
      ? {
          version: release.tag.slice(tagPrefix.length),
          notesUrl: release.notesUrl,
          download: release.zip ? { url: release.zip.url, size: formatSize(release.zip.bytes) } : null,
        }
      : null,
  };
});

export const repoUrl = 'https://github.com/lucaskumara/stk';
