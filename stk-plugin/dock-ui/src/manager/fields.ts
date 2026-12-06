import type { FieldId, PlatformId } from './types';

export interface FieldDef {
  id: FieldId;
  label: string;
  platform: PlatformId;
}

/** The optional fields, in the order they are offered. Mirrors src/manager-fields.hpp. */
export const FIELDS: FieldDef[] = [{ id: 'description', label: 'Description', platform: 'youtube' }];

export const fieldById = (id: FieldId) => FIELDS.find((f) => f.id === id)!;
