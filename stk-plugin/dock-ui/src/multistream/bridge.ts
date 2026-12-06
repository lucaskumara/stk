import { createBridge } from '../lib/bridge';
import type { Command, DockState } from './types';

export const { send, connect } = createBridge<Command, DockState>();
