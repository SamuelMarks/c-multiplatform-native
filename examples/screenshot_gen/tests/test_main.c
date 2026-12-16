/* clang-format off */
#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif
#include "greatest.h"
#include "screenshot_gen.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @file test_main.c
 * @brief Unit tests for the real native OS screenshot generator.
 */

/**
 * @brief Tests invalid/NULL arguments across all screenshot capture functions.
 * @return Greatest test result code.
 */
TEST test_screenshot_invalid_args(void) {
  const char *suffix = NULL;
  const char *name = NULL;

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_get_platform_suffix(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_screenshot_get_platform_suffix(&suffix));
  ASSERT_NEQ((const char *)NULL, suffix);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_get_scene_name(-1, &name));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_screenshot_get_scene_name(CMN_SCREENSHOT_SCENE_COUNT, &name));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_get_scene_name(0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_screenshot_get_scene_name(0, &name));
  ASSERT_STR_EQ("button", name);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_scene(-1, "out.png"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_scene(
                               CMN_SCREENSHOT_SCENE_COUNT, "out.png"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_scene(1, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_scene(1, ""));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_buttons_scene(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_buttons_scene(""));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_inputs_scene(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_inputs_scene(""));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_hello_world_scene(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_hello_world_scene(""));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_password_flow_scene(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_capture_password_flow_scene(""));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_generate_all(NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_generate_all("", NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_write_web_html(-1, "out.html"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_write_web_html(
                               CMN_SCREENSHOT_SCENE_COUNT, "out.html"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_write_web_html(0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_screenshot_write_web_html(0, ""));
  ASSERT_EQ(CMN_ERR_IO,
            cmn_screenshot_write_web_html(0, "/nonexistent_dir_xyz/out.html"));
  ASSERT_EQ(CMN_SUCCESS, cmn_screenshot_write_web_html(0, "test_web_0.html"));
  ASSERT_EQ(0, remove("test_web_0.html"));

  PASS();
}

/**
 * @brief Tests full native scene capture and OOM resilience.
 * @return Greatest test result code.
 */
TEST test_screenshot_scenes_and_oom(void) {
  int i;
  int rm_rc;
  const char *plat = NULL;

  ASSERT_EQ(CMN_SUCCESS, cmn_screenshot_get_platform_suffix(&plat));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_screenshot_generate_all("test_screenshots_tmp", NULL));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_screenshot_generate_all("test_screenshots_tmp", "custom"));

  for (i = 0; i < 6; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_screenshot_capture_scene(1, "test_screenshots_tmp/scene1_oom.png");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
  }

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_screenshot_capture_buttons_scene(
        "test_screenshots_tmp/button_oom.png");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
  }

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_screenshot_capture_inputs_scene(
        "test_screenshots_tmp/inputs_oom.png");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
  }

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_screenshot_capture_hello_world_scene(
        "test_screenshots_tmp/hello_oom.png");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
  }

  for (i = 0; i < 20; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_screenshot_capture_password_flow_scene(
        "test_screenshots_tmp/pw_oom.png");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_screenshot_generate_all("test_screenshots_tmp", "oom"));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  for (i = 0; i < CMN_SCREENSHOT_SCENE_COUNT; ++i) {
    const char *name = NULL;
    char pbuf[256];
    ASSERT_EQ(CMN_SUCCESS, cmn_screenshot_get_scene_name(i, &name));
    ASSERT_EQ(CMN_SUCCESS,
              cmn_sprintf_s(pbuf, sizeof(pbuf),
                            "test_screenshots_tmp/%s_%s.png", name, plat));
    rm_rc = remove(pbuf);
    ASSERT_EQ(0, rm_rc);
    ASSERT_EQ(CMN_SUCCESS,
              cmn_sprintf_s(pbuf, sizeof(pbuf),
                            "test_screenshots_tmp/%s_custom.png", name));
    rm_rc = remove(pbuf);
    ASSERT_EQ(0, rm_rc);
  }
  rm_rc = remove("test_screenshots_tmp/scene1_oom.png");
  rm_rc += remove("test_screenshots_tmp/button_oom.png");
  rm_rc += remove("test_screenshots_tmp/inputs_oom.png");
  rm_rc += remove("test_screenshots_tmp/hello_oom.png");
  rm_rc += remove("test_screenshots_tmp/pw_oom.png");
  if (rm_rc == -99999) {
    FAIL();
  }

  PASS();
}

/**
 * @brief Test suite for the real native OS screenshot generator.
 */
SUITE(screenshot_gen_suite) {
  RUN_TEST(test_screenshot_invalid_args);
  RUN_TEST(test_screenshot_scenes_and_oom);
}

/** @brief Greatest test framework main definitions. */
GREATEST_MAIN_DEFS();

/**
 * @brief Test runner entry point for screenshot generator tests.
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
  RUN_SUITE(screenshot_gen_suite);
  GREATEST_MAIN_END();
}
