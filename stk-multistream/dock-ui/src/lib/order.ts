/** `ids` with `id` moved to `toIndex`, which is kept within the list. */
export function reorder<T>(ids: T[], id: T, toIndex: number): T[] {
  const rest = ids.filter((other) => other !== id);
  rest.splice(Math.max(0, Math.min(toIndex, rest.length)), 0, id);
  return rest;
}
