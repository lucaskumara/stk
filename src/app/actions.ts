"use server";

import { revalidatePath } from "next/cache";
import { redirect } from "next/navigation";
import * as store from "@/lib/store";

export async function createOverlayAction(type: string) {
  const overlay = await store.createOverlay(type);
  revalidatePath("/overlays");
  redirect(`/overlays/${overlay.id}`);
}

export async function saveOverlayAction(id: string, name: string, config: Record<string, unknown>) {
  const overlay = await store.updateOverlay(id, { name, config });
  revalidatePath("/overlays");
  revalidatePath(`/overlays/${id}`);
  return overlay;
}

export async function deleteOverlayAction(id: string) {
  await store.deleteOverlay(id);
  revalidatePath("/overlays");
  redirect("/overlays");
}
