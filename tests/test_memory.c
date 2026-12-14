/* clang-format off */
#include "greatest.h"
#include "cmn/memory.h"
#include "cmn/types.h"
/* clang-format on */

/**
 * @file test_memory.c
 * @brief Unit tests for `cmn_malloc`, `cmn_calloc`, `cmn_realloc`, `cmn_free`,
 * and `cfc_allocator_t` bridging.
 */

/**
 * @brief Mock allocator `malloc_fn` delegating to saved default allocator.
 * @param ctx Pointer to saved `cfc_allocator_t`.
 * @param size Byte count.
 * @param out_ptr Output pointer.
 * @return `CFC_OK` or error.
 */
static CFC_NO_DISCARD cfc_error_e mem_test_malloc_cb(void *ctx, size_t size,
                                                     void **out_ptr) {
  const cfc_allocator_t *base = (const cfc_allocator_t *)ctx;
  return base->malloc_fn(base->ctx, size, out_ptr);
}

/**
 * @brief Mock allocator `realloc_fn` delegating to saved default allocator.
 * @param ctx Pointer to saved `cfc_allocator_t`.
 * @param ptr Existing block.
 * @param new_size New byte count.
 * @param out_ptr Output pointer.
 * @return `CFC_OK` or error.
 */
static CFC_NO_DISCARD cfc_error_e mem_test_realloc_cb(void *ctx, void *ptr,
                                                      size_t new_size,
                                                      void **out_ptr) {
  const cfc_allocator_t *base = (const cfc_allocator_t *)ctx;
  return base->realloc_fn(base->ctx, ptr, new_size, out_ptr);
}

/**
 * @brief Mock allocator `free_fn` returning `CFC_ERR_IO` after freeing via
 * saved allocator.
 * @param ctx Pointer to saved `cfc_allocator_t`.
 * @param ptr Block to free.
 * @return `CFC_ERR_IO`.
 */
static CFC_NO_DISCARD cfc_error_e mem_test_bad_free_cb(void *ctx, void *ptr) {
  const cfc_allocator_t *base = (const cfc_allocator_t *)ctx;
  cfc_error_e rc;
  rc = base->free_fn(base->ctx, ptr);
  if (rc != CFC_OK) {
    return rc;
  }
  return CFC_ERR_IO;
}

/**
 * @brief Tests `cmn_malloc` normal allocation, zero-size allocation, countdown
 * mock allocation, and NULL argument checks.
 * @return Greatest test result code.
 */
TEST test_memory_malloc(void) {
  void *ptr = NULL;
  void *cfc_ptr = NULL;
  ASSERT_EQ(CMN_ERR_INVAL, cmn_malloc(10, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(0, &ptr));
  ASSERT(ptr == NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, -1));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_malloc(10, &ptr));
  ASSERT(ptr == NULL);
  /* Verify cmn_mock_alloc_set also deterministically fails cfc_malloc! */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CFC_ERR_NOMEM, cfc_malloc(16, &cfc_ptr));
  ASSERT(cfc_ptr == NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(10, &ptr));
  ASSERT(ptr != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(10, &ptr));
  ASSERT(ptr != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  PASS();
}

/**
 * @brief Tests `cmn_calloc` zero-initialized allocation, countdown mock
 * allocation, and NULL checks.
 * @return Greatest test result code.
 */
TEST test_memory_calloc(void) {
  void *ptr = NULL;
  ASSERT_EQ(CMN_ERR_INVAL, cmn_calloc(10, 10, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_calloc(0, 10, &ptr));
  ASSERT(ptr == NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_calloc(10, 0, &ptr));
  ASSERT(ptr == NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_calloc(10, 10, &ptr));
  ASSERT(ptr == NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_calloc(10, 10, &ptr));
  ASSERT(ptr != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_calloc(10, 10, &ptr));
  ASSERT(ptr != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  PASS();
}

/**
 * @brief Tests `cmn_realloc` resizing, countdown mock allocation, shrinking to
 * zero, custom free error on zero-size realloc, and NULL checks.
 * @return Greatest test result code.
 */
TEST test_memory_realloc(void) {
  void *ptr = NULL;
  void *ptr2 = NULL;
  cfc_allocator_t saved_alloc;
  cfc_allocator_t bad_alloc;

  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(10, &ptr));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_realloc(ptr, 20, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_realloc(ptr, 20, &ptr2));
  ASSERT(ptr2 == NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_realloc(ptr, 20, &ptr2));
  ASSERT(ptr2 != NULL);
  ptr = ptr2;
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_realloc(ptr, 30, &ptr2));
  ASSERT(ptr2 != NULL);
  ptr = ptr2;
  ASSERT_EQ(CMN_SUCCESS, cmn_realloc(ptr, 0, &ptr2));
  ASSERT(ptr2 == NULL);

  /* Exercise allocator get/set validation & realloc(ptr, 0) free error */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_allocator_get_default(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_allocator_get_default(&saved_alloc));
  bad_alloc.ctx = NULL;
  bad_alloc.malloc_fn = NULL;
  bad_alloc.realloc_fn = NULL;
  bad_alloc.free_fn = NULL;
  ASSERT_EQ(CMN_ERR_INVAL, cmn_allocator_set_default(&bad_alloc));

  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(12, &ptr));
  bad_alloc.ctx = &saved_alloc;
  bad_alloc.malloc_fn = mem_test_malloc_cb;
  bad_alloc.realloc_fn = mem_test_realloc_cb;
  bad_alloc.free_fn = mem_test_bad_free_cb;
  ASSERT_EQ(CMN_SUCCESS, cmn_allocator_set_default(&bad_alloc));
  ASSERT_EQ(CMN_ERR_IO, cmn_realloc(ptr, 0, &ptr2));
  ASSERT_EQ(CMN_SUCCESS, cmn_allocator_set_default(NULL));

  PASS();
}

/**
 * @brief Tests `cmn_free` with NULL and already-freed pointers.
 * @return Greatest test result code.
 */
TEST test_memory_free(void) {
  void *ptr = NULL;
  ASSERT_EQ(CMN_ERR_INVAL, cmn_free(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(10, &ptr));
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  ASSERT(ptr == NULL);
  PASS();
}

/**
 * @brief Tests `cmn_malloc` system OOM with `SIZE_MAX`.
 * @return Greatest test result code.
 */
TEST test_memory_malloc_oom(void) {
  void *ptr = (void *)0x1;
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_malloc((size_t)-1, &ptr));
  PASS();
}

/**
 * @brief Tests `cmn_calloc` overflow/OOM with `(size_t)-1`.
 * @return Greatest test result code.
 */
TEST test_memory_calloc_oom(void) {
  void *ptr = (void *)0x1;
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_calloc((size_t)-1, (size_t)-1, &ptr));
  PASS();
}

/**
 * @brief Tests `cmn_realloc` system OOM with `(size_t)-1`.
 * @return Greatest test result code.
 */
TEST test_memory_realloc_oom(void) {
  void *ptr = NULL;
  void *ptr2 = (void *)0x1;
  ASSERT_EQ(CMN_SUCCESS, cmn_malloc(10, &ptr));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_realloc(ptr, (size_t)-1, &ptr2));
  ASSERT_EQ(CMN_SUCCESS, cmn_free(&ptr));
  PASS();
}

/**
 * @brief Test suite for memory management functions.
 */
SUITE(memory_suite) {
  RUN_TEST(test_memory_malloc);
  RUN_TEST(test_memory_calloc);
  RUN_TEST(test_memory_realloc);
  RUN_TEST(test_memory_free);
  RUN_TEST(test_memory_malloc_oom);
  RUN_TEST(test_memory_calloc_oom);
  RUN_TEST(test_memory_realloc_oom);
}
