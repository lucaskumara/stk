# stk-website

The Stream Toolkit (STK) website. For now it is a single install page for the
[STK Multistream](../stk-multistream) OBS plugin.

Plain HTML, CSS and a little JS, with no build step:

- `index.html`: the page
- `styles.css`: brand colors live as variables at the top (`--accent` etc.), with a dark-mode set
- `main.js`: footer year and the copy button
- `favicon.svg`: the STK mark

## Run locally

```bash
npx serve .
```

Or just open `index.html` in a browser.

## Download link

The Download button points to `releases/latest` on the `stk` repo. It only works once that
repo is public and has a published release containing the Windows zip
(`stk-multistream-<version>-windows-x64.zip`).
