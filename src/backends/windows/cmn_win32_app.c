/* clang-format off */
#ifndef _WIN32_WINNT
#if defined(_MSC_VER) && (_MSC_VER < 1500)
/** @brief Minimum Windows NT target version for legacy MSVC 2005 SDK headers. */
#define _WIN32_WINNT 0x0501
#else
/** @brief Minimum Windows NT target version exposing modern Win32 APIs. */
#define _WIN32_WINNT 0x0600
#endif
#endif
#include "cmn/app.h"
#include "cmn/memory.h"
#include "cmn_internal.h"
#include <winsock2.h>
#include <objbase.h>
/* clang-format on */

/**
 * @file cmn_win32_app.c
 * @brief Windows Win32 implementation of the application lifecycle.
 */

/** @brief Custom Win32 thread message ID for posted UI tasks. */
#define CMN_WM_TASK (WM_USER + 1)

/**
 * @brief Task callback function pointer type.
 */
typedef cmn_error_e (*cmn_task_fn)(void *);

/**
 * @brief Heap-allocated task payload passed via `LPARAM` to avoid ISO C
 * function-to-data pointer casts.
 */
struct win32_task_payload_s {
  cmn_task_fn task; /**< Task callback function. */
  void *userdata;   /**< User data pointer. */
};

/**
 * @brief Internal representation of a Win32 application instance.
 */
struct cmn_app_s {
  int is_running;  /**< Non-zero while message loop is running. */
  DWORD thread_id; /**< Win32 thread ID of the UI thread. */
};

/**
 * @brief Creates a new application instance.
 * @param out_app Pointer to store the created application handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_create(cmn_app_t **out_app) {
  cmn_error_e rc;
  cmn_app_t *app = NULL;

  if (out_app == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1, sizeof(cmn_app_t), (void **)&app);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

#ifndef CMN_TESTING
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
#endif

  app->is_running = 0;
  app->thread_id = GetCurrentThreadId();
  *out_app = app;
  return CMN_SUCCESS;
}

/**
 * @brief Starts the main event loop of the application.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_run(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }

  app->is_running = 1;

#ifndef CMN_TESTING
  {
    MSG msg;
    while (app->is_running && GetMessageW(&msg, NULL, 0, 0) > 0) {
      if (msg.message == CMN_WM_TASK) {
        struct win32_task_payload_s *payload =
            (struct win32_task_payload_s *)msg.lParam;
        if (payload != NULL) {
          cmn_task_fn task_fn = payload->task;
          void *ud = payload->userdata;
          cmn_error_e free_rc = cmn_free((void **)&payload);
          if (task_fn != NULL) {
            cmn_error_e task_rc = task_fn(ud);
            if (task_rc != CMN_SUCCESS) {
              app->is_running = 0;
              return cmn_error_combine(task_rc, free_rc);
            }
          }
          if (free_rc != CMN_SUCCESS) {
            app->is_running = 0;
            return free_rc;
          }
        }
      } else {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
      }
    }
  }
#endif

  return CMN_SUCCESS;
}

/**
 * @brief Signals the application's main event loop to quit.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_quit(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }

  app->is_running = 0;
  PostQuitMessage(0);

  return CMN_SUCCESS;
}

/**
 * @brief Destroys an application instance and frees its resources.
 * @param app Pointer to the application handle to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_destroy(cmn_app_t **app) {
  if (app == NULL || *app == NULL) {
    return CMN_ERR_INVAL;
  }

#ifndef CMN_TESTING
  CoUninitialize();
#endif

  return cmn_free((void **)app);
}

/**
 * @brief Posts a task to the native UI thread and clears `*inout_userdata` once
 * ownership has been transferred to synchronous execution or the native queue.
 * @param app Non-NULL application instance.
 * @param task Non-NULL task callback to execute on the UI thread.
 * @param inout_userdata Non-NULL pointer to opaque user payload pointer; set to
 * `NULL` once `task` runs or is enqueued, or left intact on enqueue failure.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_post_task_owned(cmn_app_t *app,
                                        cmn_error_e (*task)(void *),
                                        void **inout_userdata) {
  void *ud;
  if (app == NULL || task == NULL || inout_userdata == NULL) {
    return CMN_ERR_INVAL;
  }

#ifdef CMN_TESTING
  ud = *inout_userdata;
  *inout_userdata = NULL;
  return task(ud);
#else
  {
    struct win32_task_payload_s *payload = NULL;
    cmn_error_e rc =
        cmn_malloc(sizeof(struct win32_task_payload_s), (void **)&payload);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    ud = *inout_userdata;
    payload->task = task;
    payload->userdata = ud;
    if (!PostThreadMessageW(app->thread_id, CMN_WM_TASK, 0, (LPARAM)payload)) {
      return cmn_error_combine(CMN_ERR_IO, cmn_free((void **)&payload));
    }
    *inout_userdata = NULL;
  }
  return CMN_SUCCESS;
#endif
}

/**
 * @brief Posts a task to be executed on the main UI thread.
 * @param app The application instance.
 * @param task The function pointer to execute.
 * @param userdata User data passed to the task function.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_post_task(cmn_app_t *app, cmn_error_e (*task)(void *),
                              void *userdata) {
  void *ud = userdata;
  return cmn_backend_post_task_owned(app, task, &ud);
}
