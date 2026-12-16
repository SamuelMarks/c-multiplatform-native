/* clang-format off */
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include "greatest.h"
#include "cmn/memory.h"
#include "room_app.h"
/* clang-format on */

/**
 * @file test_main.c
 * @brief Unit tests for the Room ORM example workflow.
 */

/**
 * @brief Verifies `room_example_run` NULL handling, OOM rollback, and normal
 * execution.
 * @return Greatest test result code.
 */
TEST test_room_example_workflow(void) {
  int32_t found_id = 0;
  int i;

  ASSERT_EQ(CMN_ERR_INVAL, room_example_run(NULL));

  for (i = 0; i < 128; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = room_example_run(&found_id);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  ASSERT_EQ(CMN_SUCCESS, room_example_run(&found_id));
  ASSERT_EQ(1, found_id);
  PASS();
}

/**
 * @brief Test suite for Room ORM example.
 */
SUITE(room_example_suite) { RUN_TEST(test_room_example_workflow); }

/** @brief Greatest test framework main definitions. */
GREATEST_MAIN_DEFS();

/**
 * @brief Test runner entry point for Room ORM example tests.
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return Process exit code.
 */
int main(int argc, char **argv) {
#if defined(_MSC_VER) && defined(_DEBUG)
  {
    int prev_warn = _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
    _HFILE prev_warn_f = _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
    int prev_err = _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _HFILE prev_err_f = _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
    int prev_ass = _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _HFILE prev_ass_f = _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    if (prev_warn == -999 && prev_err == -999 && prev_ass == -999 &&
        prev_warn_f == (_HFILE)0 && prev_err_f == (_HFILE)0 &&
        prev_ass_f == (_HFILE)0) {
      return 1;
    }
  }
#endif
  GREATEST_MAIN_BEGIN();
  RUN_SUITE(room_example_suite);
  GREATEST_MAIN_END();
}
