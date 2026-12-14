/* clang-format off */
#include "cmn/memory.h"
/* clang-format on */

/**
 * @file memory.c
 * @brief Implementation of memory allocation wrappers delegating directly to
 * `cfc_allocator_t` and `cfc_mock_alloc_set`.
 */

#ifdef CMN_TESTING
/**
 * @brief Configures mock allocation failure for testing OOM conditions across
 * both `cmn_*` and `cfc_*` subsystems.
 * @param fail Whether to fail (1) or not (0).
 * @param count How many allocations to wait before failing.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_alloc_set(int fail, int count) {
  int clamped_count = (count < 0) ? 0 : count;
  return cmn_error_map_cfc(cfc_mock_alloc_set(fail, clamped_count));
}
#endif

/**
 * @brief Sets or resets the process-wide `cfc_allocator_t` used by both `cmn`
 * and `c-frontend-core`.
 * @param alloc Custom allocator vtable to copy, or NULL to restore the CRT
 * default allocator.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `alloc` has any NULL
 * callback.
 */
cmn_error_e cmn_allocator_set_default(const cfc_allocator_t *alloc) {
  return cmn_error_map_cfc(cfc_allocator_set_default(alloc));
}

/**
 * @brief Copies the active process-wide `cfc_allocator_t` into `out_alloc`.
 * @param out_alloc Non-NULL output struct receiving the active allocator.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `out_alloc` is NULL.
 */
cmn_error_e cmn_allocator_get_default(cfc_allocator_t *out_alloc) {
  return cmn_error_map_cfc(cfc_allocator_get_default(out_alloc));
}

/**
 * @brief Allocates uninitialized memory.
 * @param size Number of bytes to allocate.
 * @param out_ptr Pointer to store the allocated memory address.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_malloc(size_t size, void **out_ptr) {
  if (out_ptr == NULL) {
    return CMN_ERR_INVAL;
  }

  if (size == 0) {
    *out_ptr = NULL;
    return CMN_SUCCESS;
  }

  return cmn_error_map_cfc(cfc_malloc(size, out_ptr));
}

/**
 * @brief Allocates zero-initialized memory for an array.
 * @param count Number of elements.
 * @param size Size of each element.
 * @param out_ptr Pointer to store the allocated memory address.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_calloc(size_t count, size_t size, void **out_ptr) {
  cfc_error_e cfc_rc;

  if (out_ptr == NULL) {
    return CMN_ERR_INVAL;
  }

  if (count == 0 || size == 0) {
    *out_ptr = NULL;
    return CMN_SUCCESS;
  }

  cfc_rc = cfc_calloc(count, size, out_ptr);
  if (cfc_rc != CFC_OK) {
    return (cfc_rc == CFC_ERR_OVERFLOW) ? CMN_ERR_NOMEM
                                        : cmn_error_map_cfc(cfc_rc);
  }

  return CMN_SUCCESS;
}

/**
 * @brief Reallocates a memory block.
 * @param ptr Existing memory block (can be NULL).
 * @param size New size in bytes.
 * @param out_ptr Pointer to store the reallocated memory address.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_realloc(void *ptr, size_t size, void **out_ptr) {
  cfc_error_e cfc_rc;

  if (out_ptr == NULL) {
    return CMN_ERR_INVAL;
  }

  if (size == 0) {
    cfc_rc = cfc_free_ptr(ptr);
    if (cfc_rc != CFC_OK) {
      return cmn_error_map_cfc(cfc_rc);
    }
    *out_ptr = NULL;
    return CMN_SUCCESS;
  }

  return cmn_error_map_cfc(cfc_realloc(ptr, size, out_ptr));
}

/**
 * @brief Frees allocated memory and sets the pointer to NULL.
 * @param ptr Pointer to the memory pointer to be freed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_free(void **ptr) { return cmn_error_map_cfc(cfc_free(ptr)); }
