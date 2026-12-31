// Состояние сессий Claude Code. Чистая логика, тесты в test/test_claude.
#pragma once
#include <stdint.h>

#include "config.h"

// Порядок задаёт важность: если сессий несколько, показываем самую важную.
enum ClaudeState { CLAUDE_IDLE, CLAUDE_DONE, CLAUDE_WORKING, CLAUDE_ERROR, CLAUDE_WAITING };

// Имена из запроса: idle, done, working, error, waiting. false: имя неизвестно.
bool parseClaudeState(const char *name, ClaudeState &state);

struct ClaudeStatus {
  // CLAUDE_IDLE удаляет сессию.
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
