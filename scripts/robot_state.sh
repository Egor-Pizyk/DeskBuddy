#!/bin/sh
# Prints robot diagnostics: sensor axes, pose, buttons, battery.
key=$(sed -n 's/^#define STATUS_SECRET "\(.*\)"/\1/p' "$(dirname "$0")/../include/secrets.h")
printf 'header = "X-DeskBuddy-Key: %s"\n' "$key" | curl -4 -s -m 5 -K - http://deskbuddy.local/api/state
echo
