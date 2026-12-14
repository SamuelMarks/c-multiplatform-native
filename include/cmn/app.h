#ifndef CMN_APP_H
#define CMN_APP_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
#include "cfc/sync.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file app.h
 * @brief Application lifecycle management and native UI thread dispatcher
 * binding.
 */

/**
 * @defgroup cmn_app Application Lifecycle
 * @brief Application Lifecycle module.
 * @{
 */

/**
 * @brief Creates a new application instance.
 * @param out_app Pointer to store the created application handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_app_create(cmn_app_t **out_app);

/**
 * @brief Starts the main event loop of the application.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_app_run(cmn_app_t *app);

/**
 * @brief Signals the application's main event loop to quit.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_app_quit(cmn_app_t *app);

/**
 * @brief Destroys an application instance and frees its resources.
 * @param app Pointer to the application handle to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_app_destroy(cmn_app_t **app);

/**
 * @brief Posts a task to be executed on the main UI thread.
 * @param app The application instance.
 * @param task The function pointer to execute.
 * @param userdata User data passed to the task function.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_app_post_task(cmn_app_t *app,
                                             cmn_error_e (*task)(void *),
                                             void *userdata);

/**
 * @brief Builds a `cfc_ui_dispatcher_t` bound to `app`'s native main-thread
 * dispatch queue (`cmn_app_post_task`) so `cfc_effect_t`,
 * `cfc_room_dao_observe_*`, `cfc_room_sync_t`, and async form validators
 * marshal UI updates onto the native widget thread automatically.
 * @param app Non-NULL application instance.
 * @param out_dispatcher Non-NULL output receiving the configured dispatcher.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `app` or `out_dispatcher`
 * is NULL.
 */
CMN_NO_DISCARD cmn_error_e
cmn_app_get_cfc_dispatcher(cmn_app_t *app, cfc_ui_dispatcher_t *out_dispatcher);

#if defined(CMN_TESTING) && defined(__APPLE__)
/**
 * @brief Invokes the macOS application delegate methods for unit test
 * verification.
 * @param app The application instance whose delegate should be exercised.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if app is NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_macos_test_exercise_delegate(cmn_app_t *app);
#endif

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_APP_H */
