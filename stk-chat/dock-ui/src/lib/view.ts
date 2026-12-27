import type { ChatState, PlatformId } from './types';

export type View = 'loading' | 'settings' | 'firstRun' | 'allOff' | 'chats';

/** The saved tab, or the first one when that chat has been switched off. */
export function pickActive(tabs: ChatState[], savedId: PlatformId | null | undefined): ChatState | null {
  return tabs.find((chat) => chat.id === savedId) ?? tabs[0] ?? null;
}

export function chooseView(state: {
  loaded: boolean;
  settingsOpen: boolean;
  anyConfigured: boolean;
  hasActive: boolean;
}): View {
  if (!state.loaded) return 'loading';
  if (state.settingsOpen) return 'settings';
  if (!state.anyConfigured) return 'firstRun';
  if (!state.hasActive) return 'allOff';
  return 'chats';
}
