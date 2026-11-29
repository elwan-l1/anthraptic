#!/bin/sh
# Plays the vibration set for a Claude Code event: permission, done, error or subagent.
# Reads the settings from CLAUDE_PLUGIN_OPTION_* variables, set in /plugin -> anthraptic -> Configure.

# Stops on anything other than macOS, only Macs have the trackpad motor.
if [ "$(uname)" != "Darwin" ]; then
    exit 0
fi

# Picks the vibration set for this event.
case "$1" in
    permission) vibration=${CLAUDE_PLUGIN_OPTION_PERMISSION:-same} ;;
    done) vibration=${CLAUDE_PLUGIN_OPTION_DONE:-same} ;;
    error) vibration=${CLAUDE_PLUGIN_OPTION_ERROR:-same} ;;
    subagent) vibration=${CLAUDE_PLUGIN_OPTION_SUBAGENT:-off} ;;
    *) exit 0 ;;
esac

# Uses the main vibration for "same" and stops for "off".
if [ "$vibration" = "same" ]; then
    vibration=${CLAUDE_PLUGIN_OPTION_VIBRATION:-swell}
fi
if [ "$vibration" = "off" ]; then
    exit 0
fi

# Reads the plugin version from plugin.json.
root=$(cd "$(dirname "$0")/.." && pwd)
version=$(sed -n 's/.*"version": *"\([^"]*\)".*/\1/p' "$root/.claude-plugin/plugin.json" | head -n 1)

# Uses bin/anthraptic when built with `make` otherwise the copy downloaded for this version.
program=$root/bin/anthraptic
if [ ! -x "$program" ]; then
    data=${CLAUDE_PLUGIN_DATA:-$HOME/.local/share/anthraptic}
    program=$data/bin/$version/anthraptic
fi

# Downloads the program for this version from GitHub Releases, the first time only.
# Keeps it in the plugin's data folder which stays across plugin updates.
if [ ! -x "$program" ]; then
    releases=${ANTHRAPTIC_RELEASES:-https://github.com/elwan-l1/anthraptic/releases/download}
    url=$releases/v$version/anthraptic
    temp=$program.$$
    mkdir -p "$(dirname "$program")"

    # Downloads the program and its SHA-256 and stops quietly if one fails or they do not match.
    expected=$(curl -fsL --max-time 30 "$url.sha256" | cut -d ' ' -f 1)
    if ! curl -fsL --max-time 30 -o "$temp" "$url" ||
       [ "$(shasum -a 256 "$temp" | cut -d ' ' -f 1)" != "$expected" ]; then
        rm -f "$temp"
        exit 0
    fi
    chmod +x "$temp"
    mv -f "$temp" "$program"

    # Deletes the programs of older versions.
    for old in "$data"/bin/*; do
        if [ "$old" != "$data/bin/$version" ]; then
            rm -rf "$old"
        fi
    done
fi

# Plays the vibration with no output and no error to never get in Claude's way.
"$program" "$vibration" "${CLAUDE_PLUGIN_OPTION_STRENGTH:-0.85}" >/dev/null 2>&1
exit 0
