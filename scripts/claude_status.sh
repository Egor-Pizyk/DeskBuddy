#!/bin/sh
# Claude Code hook: tells the robot the session state.
# Usage: claude_status.sh working|waiting|done|error|idle, hook JSON on stdin.
# Only the state and the first 8 characters of session_id are sent out.
state="$1"
secrets="$(dirname "$0")/../include/secrets.h"
key=$(sed -n 's/^#define STATUS_SECRET "\(.*\)"/\1/p' "$secrets")
session=$(tr -d '\n' | sed -n 's/.*"session_id" *: *"\([^"]\{1,8\}\).*/\1/p')
[ -n "$key" ] || exit 0

# In the background with a short timeout: a robot that is off must not slow Claude Code down.
# The secret goes through stdin so it is not visible in the process list.
(
  printf 'header = "X-DeskBuddy-Key: %s"\n' "$key" |
    curl -4 -s -m 3 -K - -H 'Content-Type: application/json' \
      -d "{\"session\":\"$session\",\"state\":\"$state\"}" http://deskbuddy.local/api/status
) >/dev/null 2>&1 &
exit 0
