#include <unity.h>

#include "claude_status.h"

void setUp() {}
void tearDown() {}

void test_names() {
  ClaudeState s;
  TEST_ASSERT_TRUE(parseClaudeState("waiting", s));
  TEST_ASSERT_EQUAL(CLAUDE_WAITING, s);
  TEST_ASSERT_TRUE(parseClaudeState("idle", s));
  TEST_ASSERT_EQUAL(CLAUDE_IDLE, s);
  TEST_ASSERT_FALSE(parseClaudeState("", s));
  TEST_ASSERT_FALSE(parseClaudeState("WORKING", s));
}

void test_one_session() {
  ClaudeStatus c;
  TEST_ASSERT_EQUAL(CLAUDE_IDLE, c.current(0));
  c.report("a", CLAUDE_WORKING, 0);
  TEST_ASSERT_EQUAL(CLAUDE_WORKING, c.current(10));
  c.report("a", CLAUDE_DONE, 20);
  TEST_ASSERT_EQUAL(CLAUDE_DONE, c.current(30));
  c.report("a", CLAUDE_IDLE, 40);
  TEST_ASSERT_EQUAL(CLAUDE_IDLE, c.current(50));
}

void test_waiting_session_wins() {
  ClaudeStatus c;
  c.report("a", CLAUDE_WORKING, 0);
  c.report("b", CLAUDE_WAITING, 0);
  c.report("d", CLAUDE_DONE, 0);
  TEST_ASSERT_EQUAL(CLAUDE_WAITING, c.current(1));
  c.report("b", CLAUDE_WORKING, 2);
  TEST_ASSERT_EQUAL(CLAUDE_WORKING, c.current(3));
}

void test_states_expire() {
  ClaudeStatus c;
  c.report("a", CLAUDE_DONE, 0);
  TEST_ASSERT_EQUAL(CLAUDE_DONE, c.current(CLAUDE_DONE_MS - 1));
  TEST_ASSERT_EQUAL(CLAUDE_IDLE, c.current(CLAUDE_DONE_MS));
}

void test_full_table_replaces_oldest() {
  ClaudeStatus c;
  char id[2] = "a";
  c.report(id, CLAUDE_WAITING, 0);
  for (int i = 1; i <= CLAUDE_MAX_SESSIONS; i++) {
    id[0] = 'a' + i;
    c.report(id, CLAUDE_WORKING, i);
  }
  TEST_ASSERT_EQUAL(CLAUDE_WORKING, c.current(100));  // the oldest one, waiting, was evicted
}

void test_unknown_idle_changes_nothing() {
  ClaudeStatus c;
  c.report("a", CLAUDE_WORKING, 0);
  c.report("zzz", CLAUDE_IDLE, 1);
  TEST_ASSERT_EQUAL(CLAUDE_WORKING, c.current(2));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_names);
  RUN_TEST(test_one_session);
  RUN_TEST(test_waiting_session_wins);
  RUN_TEST(test_states_expire);
  RUN_TEST(test_full_table_replaces_oldest);
  RUN_TEST(test_unknown_idle_changes_nothing);
  return UNITY_END();
}
