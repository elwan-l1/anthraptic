<p align="center">
  <img src=".claude-plugin/icon.svg" width="140" alt="Anthraptic">
</p>

<h1 align="center">Anthraptic</h1>

<p align="center">Feel Claude on your MacBook trackpad: a vibration when Claude Code needs you, finishes or stops on an error.</p>

<p align="center">
  <a href="#install"><img src="https://img.shields.io/badge/macOS-12%2B-black" alt="macOS 12 or later"></a>
  <a href="https://github.com/elwan-l1/anthraptic/actions/workflows/ci.yml"><img src="https://github.com/elwan-l1/anthraptic/actions/workflows/ci.yml/badge.svg?branch=main&event=push" alt="CI status"></a>
  <a href="https://github.com/elwan-l1/anthraptic/releases"><img src="https://img.shields.io/github/downloads/elwan-l1/anthraptic/anthraptic?displayAssetName=false" alt="Downloads"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT License"></a>
</p>

> ⚠️ Anthraptic has been entirely written by [Claude Code](https://claude.com/claude-code) using Claude Opus 5.5. The project idea and guidance are mine. It is not affiliated with or endorsed by Anthropic.

A [Claude Code](https://claude.com/claude-code) plugin that vibrates your Force Touch trackpad when Claude needs
you, so you can look away while it works.

It vibrates when Claude:

- **needs you**: a permission prompt or a tool asking you a question,
- **finishes** its turn,
- **stops on an error**,
- finishes a **subagent** (off by default, it can be frequent).

You feel it only while a finger or palm is on the trackpad.

## Install

```sh
claude plugin install anthraptic --marketplace elwan-l1/anthraptic
```

Or inside Claude Code:

```
/plugin marketplace add elwan-l1/anthraptic
/plugin install anthraptic@anthraptic
```

Start a new session and that's it. Plugins installed from the terminal also work in the Claude desktop app.
The first vibration needs internet: it downloads the small program that drives the trackpad.

To update, run `claude plugin update anthraptic@anthraptic` or turn on auto-update in `/plugin` → Marketplaces.

**Needs:**

- a Mac with a Force Touch trackpad: a MacBook from 2015 on, or a Magic Trackpad 2 or newer
- macOS 12 or later
- *System Settings → Trackpad → Force Click and haptic feedback* turned on

## Vibrations

| Name | Feel |
|---|---|
| `swell` (default) | one smooth buzz that swells and fades |
| `phone` | bzz bzz, like a phone on silent |
| `knock-knock` | two heavy knocks, a pause, two more |
| `triplets` | quick triplets getting stronger, 3 times |
| `ramp-up` | taps that speed up into a buzz |
| `ramp-down` | a buzz that slows into fading taps |
| `long-buzz` | one steady buzz |
| `slow-clicks` | 5 slow clicks, 0.8 s apart |
| `bounce` | a dropped ball: knocks coming faster and softer |
| `drumroll` | a fast roll, then one heavy knock |

Every event plays the same vibration by default. With your hands on the keyboard, one vibration you know well
is easier to notice than four you have to tell apart.

## Settings

In Claude Code, open `/plugin`, pick **anthraptic** and choose **Configure**:

| Setting | Default | |
|---|---|---|
| Vibration | `swell` | what every event plays |
| Strength | `0.85` | from 0 (off) to 1 |
| When Claude needs you | `same` | `same`, `off` or any vibration |
| When Claude finishes | `same` | |
| When Claude stops on an error | `same` | |
| When a subagent finishes | `off` | |

### Turn it off for one project

Run this inside the project folder. It only changes your own settings for that folder
(`.claude/settings.local.json`), not anyone else's:

```sh
claude plugin disable anthraptic@anthraptic --scope local
```

`claude plugin enable anthraptic@anthraptic --scope local` turns it back on.

## How it works

macOS's public haptics API offers three fixed taps that only play while you touch the trackpad and an app is in
front. So Anthraptic drives the trackpad's motor directly, through `MultitouchSupport`, a private framework macOS
uses for the trackpad. Each vibration is a rhythm of 6 ms pulses: the push that Apple's own click is made of,
without the tones Apple adds to make the click audible.

All of it is one short C file, [`src/anthraptic.c`](src/anthraptic.c). The hooks call
[`hooks/play.sh`](hooks/play.sh), which reads your settings and runs `anthraptic <vibration> <strength>`. The
first time, it downloads the program built from that file for your version from
[GitHub Releases](https://github.com/elwan-l1/anthraptic/releases), checks it and keeps it until the next update.

Because the framework is private, a macOS update could break it. Thanks to
[nospeaker](https://github.com/os6/nospeaker), which showed how to play custom waveforms on the trackpad.

## Contributing

New vibrations and fixes are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Anthraptic is available under the [MIT License](LICENSE).
