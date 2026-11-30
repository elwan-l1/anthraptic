# Contributing to Anthraptic

Thanks for helping improve Anthraptic. Issues and pull requests are welcome, especially new vibrations and fixes
for other Macs and macOS versions.

## Development setup

You need a Mac with a Force Touch trackpad and Apple's Command Line Tools (`xcode-select --install`).

```sh
make          # builds bin/anthraptic
make check    # builds, checks the hook script, validates the plugin
```

## Adding a vibration

1. Write a function in the *Vibrations* section of `src/anthraptic.c`, using `tap()`, `knock()` and `pause_ms()`.
2. Add it to the `vibrations` table under it with a short description.
3. Add its name to the option lists in `.claude-plugin/plugin.json` and to the table in the README.
4. Run `make` and try it with `bin/anthraptic <name>`. Don't commit `bin/`: releases build it.

Keep the C simple: plain loops and pauses that anyone can read and change.

## Before opening a pull request

- Run `make check`.
- Keep changes focused. One pull request should do one thing.
- Update `CHANGELOG.md` and the README when user-visible behavior changes.
- Write short, imperative commit messages that start with a gitmoji, for example `✨ Add heartbeat vibration`.

## Releasing

The program isn't in the repo. The first time the plugin plays a vibration, `hooks/play.sh` downloads the one
built for its version from GitHub Releases, checks its SHA-256, and keeps it in the plugin's data folder.

1. Bump `version` in `.claude-plugin/plugin.json` and add the version to `CHANGELOG.md`.
2. Commit, then tag and push: `git tag v0.2.0 && git push origin main v0.2.0`.
3. The *Release* workflow builds the program and publishes it with its checksum.

Claude Code only offers an update when `version` changes, and the plugin downloads the program for the new
version on its next vibration. Until the release is published, new installs stay silent.
