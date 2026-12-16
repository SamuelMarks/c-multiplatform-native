/* clang-format off */
#include <string.h>
#include "greatest.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cmn/types.h"
/* clang-format on */

/**
 * @file test_string_safe.c
 * @brief Unit tests for `cmn_strcpy_s`, `cmn_strncpy_s`, `cmn_strcat_s`,
 * `cmn_strdup`, and `cmn_sprintf_s`.
 */

/**
 * @brief Tests `cmn_strcpy_s` with valid destination and source strings.
 * @return Greatest test result code.
 */
TEST test_strcpy_s_valid(void) {
  char buf[20];
  ASSERT_EQ(CMN_SUCCESS, cmn_strcpy_s(buf, sizeof(buf), "Hello, World!"));
  ASSERT_STR_EQ("Hello, World!", buf);
  PASS();
}

/**
 * @brief Tests `cmn_strcpy_s` with NULL or zero-size parameters.
 * @return Greatest test result code.
 */
TEST test_strcpy_s_invalid(void) {
  char buf[20];
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strcpy_s(NULL, sizeof(buf), "Hello"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strcpy_s(buf, 0, "Hello"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strcpy_s(buf, sizeof(buf), NULL));
  PASS();
}

/**
 * @brief Tests `cmn_strcpy_s` when the source string exceeds destination
 * buffer size.
 * @return Greatest test result code.
 */
TEST test_strcpy_s_truncate(void) {
  char buf[5];
  ASSERT_EQ(CMN_ERR_IO, cmn_strcpy_s(buf, sizeof(buf), "Hello, World!"));
  ASSERT_STR_EQ("", buf);
  PASS();
}

/**
 * @brief Tests `cmn_strncpy_s`, `cmn_strcat_s`, and `cmn_strdup`.
 * @return Greatest test result code.
 */
TEST test_strncpy_strcat_strdup(void) {
  char buf[12];
  char *dup = NULL;

  /* cmn_strncpy_s */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strncpy_s(NULL, sizeof(buf), "abcdef", 3));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strncpy_s(buf, 0, "abcdef", 3));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strncpy_s(buf, sizeof(buf), NULL, 3));
  ASSERT_EQ(CMN_SUCCESS, cmn_strncpy_s(buf, sizeof(buf), "abcdef", 3));
  ASSERT_STR_EQ("abc", buf);
  ASSERT_EQ(CMN_ERR_IO, cmn_strncpy_s(buf, 4, "abcdefghij", 8));

  /* cmn_strcat_s */
  ASSERT_EQ(CMN_SUCCESS, cmn_strcpy_s(buf, sizeof(buf), "Hi"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strcat_s(NULL, sizeof(buf), "!"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strcat_s(buf, 0, "!"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strcat_s(buf, sizeof(buf), NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_strcat_s(buf, sizeof(buf), " there!"));
  ASSERT_STR_EQ("Hi there!", buf);
  ASSERT_EQ(CMN_ERR_IO, cmn_strcat_s(buf, sizeof(buf), " overflow"));

  /* cmn_strdup */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strdup(NULL, &dup));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_strdup("abc", NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_strdup("abc", &dup));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_strdup("copied!", &dup));
  ASSERT(dup != NULL);
  ASSERT_STR_EQ("copied!", dup);
  ASSERT_EQ(CMN_SUCCESS, cmn_free((void **)&dup));

  PASS();
}

/**
 * @brief Tests `cmn_sprintf_s` formatting with valid inputs.
 * @return Greatest test result code.
 */
TEST test_sprintf_s_valid(void) {
  char buf[96];
  int32_t i32 = -42;
  uint32_t u32 = 42u;
  int64_t i64 = (int64_t)-1234567;
  uint64_t u64 = ((uint64_t)1000000u) * ((uint64_t)1000000u);
  size_t sz = (size_t)2048u;

  ASSERT_EQ(CMN_SUCCESS,
            cmn_sprintf_s(buf, sizeof(buf), "Num: %d, Str: %s", 42, "test"));
  ASSERT_STR_EQ("Num: 42, Str: test", buf);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_sprintf_s(buf, sizeof(buf),
                          CMN_INT32_FMT ":" CMN_UINT32_FMT ":" CMN_INT64_FMT
                                        ":" CMN_UINT64_FMT ":" CMN_SIZE_FMT
                                        ":" CMN_NUM_FORMAT,
                          (int)i32, (unsigned int)u32, i64, u64, sz, i64));
  ASSERT_STR_EQ("-42:42:-1234567:1000000000000:2048:-1234567", buf);
  PASS();
}

/**
 * @brief Tests `cmn_sprintf_s` with NULL or zero-size arguments.
 * @return Greatest test result code.
 */
TEST test_sprintf_s_invalid(void) {
  char buf[20];
  ASSERT_EQ(CMN_ERR_INVAL, cmn_sprintf_s(NULL, sizeof(buf), "%s", "Hello"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_sprintf_s(buf, 0, "%s", "Hello"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_sprintf_s(buf, sizeof(buf), NULL));
  PASS();
}

/**
 * @brief Tests `cmn_sprintf_s` buffer overflow detection.
 * @return Greatest test result code.
 */
TEST test_sprintf_s_truncate(void) {
  char buf[5];
  ASSERT_EQ(CMN_ERR_IO, cmn_sprintf_s(buf, sizeof(buf), "Hello, %s!", "World"));
  ASSERT_STR_EQ("", buf);
  PASS();
}

/**
 * @brief Tests `cmn_sprintf_s` when `vsnprintf` returns a negative encoding
 * error.
 * @return Greatest test result code.
 */
TEST test_sprintf_s_encoding_error(void) {
  char buf[64];
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_vsnprintf_set(1));
  ASSERT_EQ(CMN_ERR_IO, cmn_sprintf_s(buf, sizeof(buf), "%s", "Hello"));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_vsnprintf_set(0));
  PASS();
}

/**
 * @brief Test suite for safe string operations.
 */
SUITE(string_safe_suite) {
  RUN_TEST(test_strcpy_s_valid);
  RUN_TEST(test_strcpy_s_invalid);
  RUN_TEST(test_strcpy_s_truncate);
  RUN_TEST(test_strncpy_strcat_strdup);
  RUN_TEST(test_sprintf_s_valid);
  RUN_TEST(test_sprintf_s_invalid);
  RUN_TEST(test_sprintf_s_truncate);
  RUN_TEST(test_sprintf_s_encoding_error);
}
