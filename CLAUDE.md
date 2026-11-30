# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

`stk` is a monorepo. Each project keeps to its own folder and does not reach into another's.

- `stk-multistream/`: OBS Studio plugin (C++/Qt). Read `stk-multistream/CLAUDE.md` before working on it.
- `stk-website/`: the website, plain HTML/CSS/JS with no build step. See `stk-website/README.md`.

CI lives in the root `.github/`; the plugin's build scripts are in `stk-multistream/.github/scripts/`.
Release tags are prefixed per project (`multistream-v1.2.3`).
