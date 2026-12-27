import type { Badge } from './messages.ts';

// Kick sends its role badges without an image, so these are drawn here with the symbol and color Kick uses
// for each. Keyed by the badge's `type`, on a 20 by 20 canvas.
const DARK = '#111';
const ICONS: Record<string, string> = {
  broadcaster:
    '<g fill="none" stroke="#d633ff" stroke-width="1.8" stroke-linecap="round"><path d="M4.5 9.5a5.5 5.5 0 0 0 11 0M10 15v3.5M6.5 18.5h7"/></g><rect x="7" y="1" width="6" height="11.5" rx="3" fill="#f066ff"/>',
  moderator:
    `<rect x="1" y="1" width="18" height="18" rx="3" fill="#00a8ff"/><g fill="${DARK}" transform="rotate(45 10 10)"><rect x="5" y="3.5" width="10" height="5.5" rx="1"/><rect x="8.8" y="8" width="2.4" height="9.5" rx="1"/></g>`,
  vip:
    `<rect x="1" y="1" width="18" height="18" rx="3" fill="#ffa800"/><path fill="${DARK}" d="M4 6.5 7.3 9 10 4.5 12.7 9 16 6.5 14.8 15H5.2z"/>`,
  og:
    '<g fill="none" stroke="#00e5ff" stroke-width="2.8"><rect x="2.4" y="4.4" width="5.2" height="11.2" rx="1.6"/><path d="M18 6.6V6a1.6 1.6 0 0 0-1.6-1.6h-2.6A1.6 1.6 0 0 0 12.2 6v8a1.6 1.6 0 0 0 1.6 1.6h3.2v-5h-2.4"/></g>',
  founder:
    `<circle cx="10" cy="10" r="9" fill="#ffb800"/><circle cx="10" cy="10" r="7" fill="#ffd34d"/><path fill="${DARK}" d="M9.4 5.5h2v9H9.1V8.2l-1.6.9V7z"/>`,
  subscriber: '<path fill="#a6e000" d="M10 1q1.6 7.4 9 9-7.4 1.6-9 9-1.6-7.4-9-9 7.4-1.6 9-9z"/>',
  sub_gifter:
    '<path fill="#53fc18" d="M2 6h16v4H2zM3.2 11h13.6v8H3.2z"/><path fill="#2b9e00" d="M3.2 10h13.6v1.6H3.2zM8.6 6h2.8v13H8.6z"/><path fill="#53fc18" d="M9.6 6 7.8 2H4.2l2 4zM10.4 6l1.8-4h3.6l-2 4z"/>',
  staff:
    `<rect x="1" y="1" width="18" height="18" rx="3" fill="#00ff5e"/><path fill="${DARK}" d="M5 4.5h4v3.6h1.6V6.3h1.6V4.5H15v4h-1.6v1.6h-1.6v1.6h1.6v1.6H15v3.2h-2.8v-1.6h-1.6v-1.8H9v3.4H5z"/>`,
  sidekick:
    `<path fill="#ff4b33" d="M1 7q4.5-2.6 9 0 4.5-2.6 9 0 0 7-5 7-2.6 0-4-2.4Q8.6 14 6 14 1 14 1 7z"/><path fill="${DARK}" d="M3.8 9q2.2-1 4 1-2.6 2-4-1zM16.2 9q-2.2-1-4 1 2.6 2 4-1z"/>`,
  verified:
    `<g fill="#1fff5a"><rect x="3.5" y="3.5" width="13" height="13" rx="1.5"/><rect x="3.5" y="3.5" width="13" height="13" rx="1.5" transform="rotate(30 10 10)"/><rect x="3.5" y="3.5" width="13" height="13" rx="1.5" transform="rotate(60 10 10)"/></g><path fill="none" stroke="${DARK}" stroke-width="2.4" d="m6 10.2 2.8 2.8L14 7.6"/>`,
  bot:
    `<path stroke="#0a7fc2" stroke-width="1.6" d="M10 5V2"/><circle cx="10" cy="2" r="1.5" fill="#4fd0ff"/><rect x="1" y="8" width="18" height="6" rx="2" fill="#0a7fc2"/><rect x="2.8" y="4.5" width="14.4" height="13" rx="4.5" fill="#2bb5f5"/><rect x="5" y="8" width="10" height="5.5" rx="2.7" fill="${DARK}"/><path stroke="#7fe0ff" stroke-width="1.8" stroke-linecap="round" d="M8 10v1.5M12 10v1.5"/>`,
};

/** A role Kick has added since is left as its label. */
export function kickRoleBadge(type: string, label: string): Badge {
  if (!Object.hasOwn(ICONS, type)) return { label };
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 20 20" width="64" height="64">${ICONS[type]}</svg>`;
  return { label, url: `data:image/svg+xml,${encodeURIComponent(svg)}` };
}
