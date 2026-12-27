import type { PlatformState } from './types';

/** Alert past this share of dropped frames. */
export const DROP_ALERT = 0.05;

/** What a live extra row shows: bitrate and dropped frames. Null until frames have been sent. */
export function healthStatus(p: Pick<PlatformState, 'kbps' | 'dropped' | 'total'>) {
  if (p.total <= 0) return null;
  const share = p.dropped / p.total;
  return {
    text: `${(p.kbps / 1000).toFixed(1)} Mbps, ${(share * 100).toFixed(1)}% dropped`,
    alert: share > DROP_ALERT,
    title: `${p.dropped} of ${p.total} frames dropped`,
  };
}
