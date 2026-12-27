import type { PlatformState } from './types';
import { checkServerUrl, checkStreamKey } from './validation.ts';

export interface SavedFields {
  serverUrl?: string;
  streamKey?: string;
}

/**
 * What to save from the form. An empty field on a set-up platform is left out, which keeps its saved
 * value. `error` is what to tell the user instead of saving.
 */
export function fieldsToSave(
  platform: Pick<PlatformState, 'configured' | 'needsServer'>,
  typed: { server: string; key: string },
): { fields: SavedFields; error: string } {
  const fields: SavedFields = {};
  const server = typed.server.trim();
  const key = typed.key.trim();
  if (platform.needsServer && (server || !platform.configured)) fields.serverUrl = server;
  if (key || !platform.configured) fields.streamKey = key;

  const error =
    (fields.serverUrl !== undefined ? checkServerUrl(fields.serverUrl) : '') ||
    (fields.streamKey !== undefined ? checkStreamKey(fields.streamKey) : '');
  return { fields, error };
}
