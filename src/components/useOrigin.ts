"use client";

import { useSyncExternalStore } from "react";

const noopSubscribe = () => () => {};

/** The site's origin in the browser, or "" during server rendering. */
export function useOrigin(): string {
  return useSyncExternalStore(noopSubscribe, () => window.location.origin, () => "");
}
