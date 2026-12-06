// The list with the item `id` moved to `toIndex` (clamped to the list). A new array; `items` is unchanged.
export function reorder<T extends { id: string }>(items: readonly T[], id: T['id'], toIndex: number): T[] {
  const item = items.find((i) => i.id === id);
  if (!item) return [...items];
  const rest = items.filter((i) => i.id !== id);
  rest.splice(Math.max(0, Math.min(toIndex, rest.length)), 0, item);
  return rest;
}
