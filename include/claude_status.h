// State of Claude Code sessions. Pure logic, tests in test/test_claude.
#pragma once
#include <stdint.h>

#include "config.h"

// The order sets priority: with several sessions, the most important one is shown.
enum ClaudeState { CLAUDE_IDLE, CLAUDE_DONE, CLAUDE_WORKING, CLAUDE_ERROR, CLAUDE_WAITING };

// Names from the request: idle, done, working, error, waiting. false: unknown name.
bool parseClaudeState(const char *name, ClaudeState &state);

struct ClaudeStatus {
  // CLAUDE_IDLE removes the session.
  void report(const char *session, ClaudeState state, uint32_t now);
  ClaudeState current(uint32_t now) const;

 private:
  struct Session {
    char id[CLAUDE_ID_LENGTH + 1];
    ClaudeState state;
    uint32_t updatedMs;
  };
  Session sessions[CLAUDE_MAX_SESSIONS] = {};
};
