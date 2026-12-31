#!/bin/sh
# Хук Claude Code: сообщает роботу состояние сессии.
# Использование: claude_status.sh working|waiting|done|error|idle, JSON хука на stdin.
# Наружу уходят только состояние и первые 8 символов session_id.
state="$1"
secrets="$(dirname "$0")/../include/secrets.h"
key=$(sed -n 's/^#define STATUS_SECRET "\(.*\)"/\1/p' "$secrets")
session=$(tr -d '\n' | sed -n 's/.*"session_id" *: *"\([^"]\{1,8\}\).*/\1/p')
[ -n "$key" ] || exit 0

# В фоне и с коротким таймаутом: выключенный робот не должен тормозить Claude Code.
# Секрет передаём через stdin, чтобы его не было видно в списке процессов.
(
  printf 'header = "X-DeskBuddy-Key: %s"\n' "$key" |
    curl -4 -s -m 3 -K - -H 'Content-Type: application/json' \
      -d "{\"session\":\"$session\",\"state\":\"$state\"}" http://deskbuddy.local/api/status
) >/dev/null 2>&1 &
exit 0
