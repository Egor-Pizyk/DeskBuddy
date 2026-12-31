#include "claude_status.h"

#include <string.h>

static const char *NAMES[] = {"idle", "done", "working", "error", "waiting"};
static const uint32_t LIFETIME_MS[] = {0, CLAUDE_DONE_MS, CLAUDE_WORKING_MS, CLAUDE_ERROR_MS, CLAUDE_WAITING_MS};

bool parseClaudeState(const char *name, ClaudeState &state) {
  for (int i = CLAUDE_IDLE; i <= CLAUDE_WAITING; i++) {
    if (strcmp(name, NAMES[i]) == 0) {
      state = (ClaudeState)i;
      return true;
    }
  }
  return false;
}

void ClaudeStatus::report(const char *session, ClaudeState state, uint32_t now) {
  Session *slot = nullptr;
  for (Session &s : sessions) {
    if (s.state != CLAUDE_IDLE && strncmp(s.id, session, CLAUDE_ID_LENGTH) == 0) slot = &s;
  }
  if (!slot) {
    if (state == CLAUDE_IDLE) return;
    slot = &sessions[0];  // свободное место, а если его нет, самая старая сессия
    for (Session &s : sessions) {
      if (slot->state == CLAUDE_IDLE) break;
      if (s.state == CLAUDE_IDLE || now - s.updatedMs > now - slot->updatedMs) slot = &s;
    }
    strncpy(slot->id, session, CLAUDE_ID_LENGTH);
    slot->id[CLAUDE_ID_LENGTH] = 0;
  }
  slot->state = state;
  slot->updatedMs = now;
}

ClaudeState ClaudeStatus::current(uint32_t now) const {
  ClaudeState result = CLAUDE_IDLE;
  for (const Session &s : sessions) {
    if (s.state > result && now - s.updatedMs < LIFETIME_MS[s.state]) result = s.state;
  }
  return result;
}
