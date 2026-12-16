/* clang-format off */
#include "greatest.h"
#include "../src/cmn_internal.h"
#include "cmn/app.h"
#include "cmn/error.h"
#include "cmn/memory.h"
/* clang-format on */

/**
 * @file test_error.c
 * @brief Unit tests for `cmn_error_string`, `cmn_error_from_cfc`,
 * `cmn_error_to_cfc`, and `cmn_app_get_cfc_dispatcher`.
 */

/**
 * @brief Mock allocator `malloc_fn` delegating to CRT `malloc` via saved
 * default allocator.
 * @param ctx Pointer to saved `cfc_allocator_t`.
 * @param size Byte count to allocate.
 * @param out_ptr Output pointer receiving allocated address.
 * @return CFC_OK on success, or error code.
 */
static CFC_NO_DISCARD cfc_error_e mock_fail_free_malloc(void *ctx, size_t size,
                                                        void **out_ptr) {
  const cfc_allocator_t *base = (const cfc_allocator_t *)ctx;
  return base->malloc_fn(base->ctx, size, out_ptr);
}

/**
 * @brief Mock allocator `realloc_fn` delegating to saved default allocator.
 * @param ctx Pointer to saved `cfc_allocator_t`.
 * @param ptr Existing block pointer.
 * @param new_size New byte count.
 * @param out_ptr Output pointer receiving resized address.
 * @return CFC_OK on success, or error code.
 */
static CFC_NO_DISCARD cfc_error_e mock_fail_free_realloc(void *ctx, void *ptr,
                                                         size_t new_size,
                                                         void **out_ptr) {
  const cfc_allocator_t *base = (const cfc_allocator_t *)ctx;
  return base->realloc_fn(base->ctx, ptr, new_size, out_ptr);
}

/**
 * @brief Mock allocator `free_fn` that frees via base allocator and returns
 * `CFC_ERR_IO` to test `free_rc != CFC_OK` error percolation.
 * @param ctx Pointer to saved `cfc_allocator_t`.
 * @param ptr Block to free.
 * @return Always `CFC_ERR_IO`.
 */
static CFC_NO_DISCARD cfc_error_e mock_fail_free_cb(void *ctx, void *ptr) {
  const cfc_allocator_t *base = (const cfc_allocator_t *)ctx;
  cfc_error_e rc;
  rc = base->free_fn(base->ctx, ptr);
  if (rc != CFC_OK) {
    return rc;
  }
  return CFC_ERR_IO;
}

/**
 * @brief Successful UI dispatch task incrementing an integer counter.
 * @param arg Pointer to `int` counter.
 * @return `CFC_OK`.
 */
static CFC_NO_DISCARD cfc_error_e dispatch_ok_task(void *arg) {
  int *counter = (int *)arg;
  if (counter != NULL) {
    *counter += 1;
  }
  return CFC_OK;
}

/**
 * @brief Failing UI dispatch task returning `CFC_ERR_SYNC`.
 * @param arg Optional pointer to `int` counter.
 * @return `CFC_ERR_SYNC`.
 */
static CFC_NO_DISCARD cfc_error_e dispatch_fail_task(void *arg) {
  int *counter = (int *)arg;
  if (counter != NULL) {
    *counter += 10;
  }
  return CFC_ERR_SYNC;
}

/**
 * @brief Successful native UI post-task callback incrementing an `int` counter.
 * @param userdata Pointer to `int` counter.
 * @return `CMN_SUCCESS`.
 */
static CMN_NO_DISCARD cmn_error_e mock_owned_task_ok(void *userdata) {
  int *counter = (int *)userdata;
  if (counter != NULL) {
    *counter += 100;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Verifies `cmn_error_string` returns `CMN_ERR_INVAL` when `out_str` is
 * NULL.
 * @return Greatest test result code.
 */
TEST test_error_string_null(void) {
  ASSERT_EQ(CMN_ERR_INVAL, cmn_error_string(CMN_SUCCESS, NULL));
  PASS();
}

/**
 * @brief Verifies `cmn_error_string` descriptions for all `cmn_error_e` values.
 * @return Greatest test result code.
 */
TEST test_error_string_values(void) {
  const char *str = NULL;
  int code;

  ASSERT_EQ(CMN_SUCCESS, cmn_error_string(CMN_SUCCESS, &str));
  ASSERT_STR_EQ("Success", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_error_string(CMN_ERR_NOMEM, &str));
  ASSERT_STR_EQ("Out of memory", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_error_string(CMN_ERR_INVAL, &str));
  ASSERT_STR_EQ("Invalid argument", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_error_string(CMN_ERR_NOT_FOUND, &str));
  ASSERT_STR_EQ("Not found", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_error_string(CMN_ERR_IO, &str));
  ASSERT_STR_EQ("I/O error", str);

  for (code = (int)CMN_ERR_DB; code <= (int)CMN_ERR_UNSUPPORTED; ++code) {
    str = NULL;
    ASSERT_EQ(CMN_SUCCESS, cmn_error_string((cmn_error_e)code, &str));
    ASSERT(str != NULL);
    ASSERT(str[0] != '\0');
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_error_string((cmn_error_e)9999, &str));
  ASSERT_STR_EQ("Unknown error", str);

  PASS();
}

/**
 * @brief Verifies bidirectional `cfc_error_e` <-> `cmn_error_e` mapping across
 * every enumerator and out-of-range fallback.
 * @return Greatest test result code.
 */
TEST test_error_cfc_translation(void) {
  cmn_error_e cmn_err = CMN_ERR_IO;
  cfc_error_e cfc_err = CFC_ERR_IO;
  int i;

  ASSERT_EQ(CMN_ERR_INVAL, cmn_error_from_cfc(CFC_OK, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_error_to_cfc(CMN_SUCCESS, NULL));

  for (i = 0; i <= (int)CFC_ERR_UNSUPPORTED; ++i) {
    ASSERT_EQ(CMN_SUCCESS, cmn_error_from_cfc((cfc_error_e)i, &cmn_err));
    ASSERT_EQ(i, (int)cmn_err);
    ASSERT_EQ(CMN_SUCCESS, cmn_error_to_cfc(cmn_err, &cfc_err));
    ASSERT_EQ(i, (int)cfc_err);
  }

  ASSERT_EQ(CMN_ERR_IO, cmn_error_map_cfc((cfc_error_e)-1));
  ASSERT_EQ(CMN_ERR_IO, cmn_error_map_cfc((cfc_error_e)9999));
  ASSERT_EQ(CFC_ERR_IO, cmn_error_map_to_cfc((cmn_error_e)-1));
  ASSERT_EQ(CFC_ERR_IO, cmn_error_map_to_cfc((cmn_error_e)9999));

  ASSERT_EQ(CMN_SUCCESS, cmn_error_from_cfc((cfc_error_e)-1, &cmn_err));
  ASSERT_EQ(CMN_ERR_IO, cmn_err);
  ASSERT_EQ(CMN_SUCCESS, cmn_error_from_cfc((cfc_error_e)9999, &cmn_err));
  ASSERT_EQ(CMN_ERR_IO, cmn_err);

  ASSERT_EQ(CMN_SUCCESS, cmn_error_to_cfc((cmn_error_e)-1, &cfc_err));
  ASSERT_EQ(CFC_ERR_IO, cfc_err);
  ASSERT_EQ(CMN_SUCCESS, cmn_error_to_cfc((cmn_error_e)9999, &cfc_err));
  ASSERT_EQ(CFC_ERR_IO, cfc_err);

  ASSERT_EQ(CMN_SUCCESS, cmn_error_combine(CMN_SUCCESS, CMN_SUCCESS));
  ASSERT_EQ(CMN_ERR_IO, cmn_error_combine(CMN_SUCCESS, CMN_ERR_IO));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_error_combine(CMN_ERR_NOMEM, CMN_SUCCESS));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_error_combine(CMN_ERR_NOMEM, CMN_ERR_IO));

  PASS();
}

/**
 * @brief Verifies `cmn_app_get_cfc_dispatcher` marshaling, OOM handling, task
 * error percolation, and deallocator failure percolation.
 * @return Greatest test result code.
 */
TEST test_app_cfc_dispatcher(void) {
  cmn_app_t *app = NULL;
  cfc_ui_dispatcher_t disp;
  cfc_allocator_t saved_alloc;
  cfc_allocator_t bad_free_alloc;
  int counter = 0;

  ASSERT_EQ(CMN_ERR_INVAL, cmn_app_get_cfc_dispatcher(NULL, &disp));
  ASSERT_EQ(CMN_SUCCESS, cmn_app_create(&app));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_app_get_cfc_dispatcher(app, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_app_get_cfc_dispatcher(app, &disp));
  ASSERT(disp.dispatch_fn != NULL);
  ASSERT(disp.ui_ctx == (void *)app);

  /* Direct callback validation checks */
  ASSERT_EQ(CFC_ERR_INVAL, disp.dispatch_fn(NULL, NULL, app));
  ASSERT_EQ(CFC_ERR_INVAL, disp.dispatch_fn(dispatch_ok_task, &counter, NULL));

  /* Normal dispatch execution */
  ASSERT_EQ(CFC_OK, cfc_ui_dispatch(&disp, dispatch_ok_task, &counter));
  ASSERT_EQ(1, counter);

  /* Task error percolation */
  ASSERT_EQ(CFC_ERR_SYNC, cfc_ui_dispatch(&disp, dispatch_fail_task, &counter));
  ASSERT_EQ(11, counter);

  /* OOM on trampoline allocation via cmn_mock_alloc_set */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CFC_ERR_NOMEM, cfc_ui_dispatch(&disp, dispatch_ok_task, &counter));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
  ASSERT_EQ(11, counter);

  /* Custom allocator free_fn failure inside trampoline runner */
  ASSERT_EQ(CMN_SUCCESS, cmn_allocator_get_default(&saved_alloc));
  bad_free_alloc.ctx = &saved_alloc;
  bad_free_alloc.malloc_fn = mock_fail_free_malloc;
  bad_free_alloc.realloc_fn = mock_fail_free_realloc;
  bad_free_alloc.free_fn = mock_fail_free_cb;
  ASSERT_EQ(CMN_SUCCESS, cmn_allocator_set_default(&bad_free_alloc));
  ASSERT_EQ(CFC_ERR_IO, cfc_ui_dispatch(&disp, dispatch_ok_task, &counter));
  ASSERT_EQ(CMN_SUCCESS, cmn_allocator_set_default(NULL));

  /* Ownership-aware post_task validation and synchronous consumption */
  {
    void *owned_arg = &counter;
    ASSERT_EQ(CMN_ERR_INVAL, cmn_backend_post_task_owned(
                                 NULL, mock_owned_task_ok, &owned_arg));
    ASSERT_EQ((void *)&counter, owned_arg);
    ASSERT_EQ(CMN_ERR_INVAL,
              cmn_backend_post_task_owned(app, NULL, &owned_arg));
    ASSERT_EQ((void *)&counter, owned_arg);
    ASSERT_EQ(CMN_ERR_INVAL,
              cmn_backend_post_task_owned(app, mock_owned_task_ok, NULL));
    ASSERT_EQ(CMN_SUCCESS,
              cmn_backend_post_task_owned(app, mock_owned_task_ok, &owned_arg));
    ASSERT_EQ((void *)NULL, owned_arg);
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_app_destroy(&app));
  PASS();
}

/**
 * @brief Test suite for error string mapping, cfc error translation, and UI
 * dispatcher bridging.
 */
SUITE(error_suite) {
  RUN_TEST(test_error_string_null);
  RUN_TEST(test_error_string_values);
  RUN_TEST(test_error_cfc_translation);
  RUN_TEST(test_app_cfc_dispatcher);
}
