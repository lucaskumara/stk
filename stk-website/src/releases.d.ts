// Filled in at build time by the githubReleases plugin in vite.config.ts.
declare module 'virtual:releases' {
  export interface Release {
    tag: string;
    notesUrl: string;
    zip: { url: string; bytes: number } | null;
  }
  /** The repo's published releases (no drafts or pre-releases), newest first. */
  export const releases: Release[];
}
