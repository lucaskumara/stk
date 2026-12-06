// Mirrors Validation:: in destination-config.hpp so the form can explain problems before saving.
// C++ checks again on save; this copy is only for quick feedback.

const MAX_KEY_LENGTH = 512;
const MAX_URL_LENGTH = 1024;

function hasUnsafeCharacters(text: string) {
  for (const ch of text) {
    const code = ch.codePointAt(0)!;
    if (code <= 0x20 || code >= 0x7f) return true;
  }
  return false;
}

export function checkStreamKey(key: string): string {
  if (!key) return 'Enter your stream key.';
  if (key.length > MAX_KEY_LENGTH) return 'That stream key is too long.';
  if (hasUnsafeCharacters(key))
    return "The stream key can't contain spaces or special characters. Try copying it again.";
  return '';
}

export function checkServerUrl(url: string): string {
  if (!url) return 'Enter the server URL.';
  if (url.length > MAX_URL_LENGTH || hasUnsafeCharacters(url))
    return "That server URL isn't valid. Try copying it again.";
  const lower = url.toLowerCase();
  if (!lower.startsWith('rtmp://') && !lower.startsWith('rtmps://'))
    return 'The server URL must start with rtmp:// or rtmps://';
  try {
    if (!new URL(url).host) throw new Error();
  } catch {
    return "That server URL isn't valid. It should look like rtmps://host/app";
  }
  return '';
}
