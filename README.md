# STK (Stream Toolkit)

Tools for streamers, kept in one repository.

| Folder | What it is |
|---|---|
| [stk-multistream](stk-multistream) | OBS Studio plugin that streams to several destinations at once (C++/Qt) |
| [stk-website](stk-website) | The Stream Toolkit website (HTML, CSS and JS) |

Each folder has its own README and is built on its own. Run its commands from inside that folder.

## CI and releases

Workflows live in `.github/` and build the plugin only when `stk-multistream/` or `.github/` changes.
To draft a plugin release, push a tag such as `multistream-v1.0.0`.

## License

The plugin is licensed under [stk-multistream/LICENSE](stk-multistream/LICENSE). The website has no license file.
