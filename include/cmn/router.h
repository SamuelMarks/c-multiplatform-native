#ifndef CMN_ROUTER_H
#define CMN_ROUTER_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
#include "cmn/widget.h"
#include "cfc/predictive_back.h"
#include "cfc/router.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file router.h
 * @brief Native widget routing, view mounting, deep linking, route guards,
 * back/forward history stack, and predictive-back edge-swipe gestures backed by
 * `c-frontend-core` (`cfc/router.h`, `cfc/predictive_back.h`).
 */

/**
 * @defgroup cmn_router Router and Deep Linking
 * @brief Router and Deep Linking module.
 * @{
 */

/** @brief Legacy constant preserved for source compatibility (routes and
 * parameters are dynamically sized without fixed cap). */
#define CMN_MAX_ROUTE_PARAMS 8

/**
 * @brief Callback function type for creating a view for a matched route using
 * positional parameter strings.
 * @param userdata User data passed during route registration.
 * @param params Array of null-terminated route parameter strings.
 * @param param_count Number of route parameters.
 * @param out_widget Pointer to store the created root widget for the view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_route_factory_fn)(void *userdata, const char **params,
                                            size_t param_count,
                                            void **out_widget);

/**
 * @brief Extended route factory callback receiving the full
 * `cfc_route_request_t` (named/wildcard params, query params, fragment, state).
 * @param req Matched `cfc_route_request_t` handle.
 * @param userdata User data passed during route registration.
 * @param out_widget Pointer to store the created root widget for the view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_route_request_factory_fn)(
    const cfc_route_request_t *req, void *userdata, void **out_widget);

/**
 * @brief Creates a new router instance bound to a parent container or window
 * (`CFC_STACK_DESTROY_ON_PUSH` lifecycle).
 * @param container The parent container widget (`cmn_container_t *`,
 * `cmn_window_t *`, `cmn_vbox_t *`, `cmn_hbox_t *`, `cmn_flex_t *`, or
 * `cmn_grid_t *`) where routed views will be mounted.
 * @param out_router Pointer to store the created router.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_create(void *container,
                                             cmn_router_t **out_router);

/**
 * @brief Registers a route pattern and its positional-parameter view factory
 * with the router.
 * @param router The router instance.
 * @param route_pattern The route pattern (e.g., `"/users/:id"` or wildcard
 * tail).
 * @param factory The factory function to create the view.
 * @param userdata User data passed to the factory function.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_register(cmn_router_t *router,
                                               const char *route_pattern,
                                               cmn_route_factory_fn factory,
                                               void *userdata);

/**
 * @brief Invokes a positional `cmn_route_factory_fn` from a
 * `cfc_route_request_t` using `cfc_route_request_get_positional_params`.
 * @param req Non-NULL `cfc_route_request_t` handle.
 * @param factory Non-NULL positional route factory callback.
 * @param userdata Opaque user pointer forwarded to `factory`.
 * @param out_widget Non-NULL output pointer receiving the created view widget.
 * @return CMN_SUCCESS on success, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_invoke_positional_factory(
    const cfc_route_request_t *req, cmn_route_factory_fn factory,
    void *userdata, void **out_widget);

/**
 * @brief Registers a route pattern with a full `cfc_route_request_t` factory
 * callback exposing named parameters, query strings, and URL fragments.
 * @param router The router instance.
 * @param route_pattern The route pattern (e.g., `"/users/:id"`).
 * @param factory The request-aware factory callback.
 * @param userdata User data passed to the factory callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_register_request(
    cmn_router_t *router, const char *route_pattern,
    cmn_route_request_factory_fn factory, void *userdata);

/**
 * @brief Appends a `can_activate` route guard evaluated before entering routes.
 * @param router The router instance.
 * @param guard_fn Guard callback returning `CFC_GUARD_ALLOW`, `BLOCK`, or
 * `REDIRECT`.
 * @param userdata Opaque pointer forwarded to `guard_fn`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_add_can_activate_guard(
    cmn_router_t *router, cfc_route_guard_fn guard_fn, void *userdata);

/**
 * @brief Appends a `can_deactivate` route guard evaluated before leaving the
 * active route.
 * @param router The router instance.
 * @param guard_fn Guard callback returning `CFC_GUARD_ALLOW`, `BLOCK`, or
 * `REDIRECT`.
 * @param userdata Opaque pointer forwarded to `guard_fn`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_add_can_deactivate_guard(
    cmn_router_t *router, cfc_route_guard_fn guard_fn, void *userdata);

/**
 * @brief Navigates to a specific path or URI, instantiating and mounting the
 * matched view.
 * @param router The router instance.
 * @param path The path or URI to navigate to.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_navigate(cmn_router_t *router,
                                               const char *path);

/**
 * @brief Navigates one step backward in the router's history stack.
 * @param router The router instance.
 * @return CMN_SUCCESS on success, `CMN_ERR_EMPTY_STACK` if no back entry
 * exists, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_back(cmn_router_t *router);

/**
 * @brief Navigates one step forward in the router's history stack.
 * @param router The router instance.
 * @return CMN_SUCCESS on success, `CMN_ERR_EMPTY_STACK` if no forward entry
 * exists, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_forward(cmn_router_t *router);

/**
 * @brief Checks whether backward history navigation is currently available.
 * @param router The router instance.
 * @param out_can Non-NULL pointer receiving `CMN_TRUE` or `CMN_FALSE`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_can_go_back(const cmn_router_t *router,
                                                  cmn_bool_t *out_can);

/**
 * @brief Checks whether forward history navigation is currently available.
 * @param router The router instance.
 * @param out_can Non-NULL pointer receiving `CMN_TRUE` or `CMN_FALSE`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_can_go_forward(const cmn_router_t *router,
                                                     cmn_bool_t *out_can);

/**
 * @brief Handles a deep link URL by normalizing the URI and navigating to it.
 * @param router The router instance.
 * @param url The deep link URL (e.g., `"myapp://host/users/123?tab=1#bio"` or
 * `"myapp://login"`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_handle_deep_link(cmn_router_t *router,
                                                       const char *url);

/**
 * @brief Gets the current active normalized path of the router (`""` before any
 * navigation).
 * @param router The router instance.
 * @param out_path Pointer to store the current path string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_get_current_path(cmn_router_t *router,
                                                       const char **out_path);

/**
 * @brief Retrieves the underlying `cfc_router_t *` handle (providing reactive
 * path/can_go_back/can_go_forward signals and WASM HTML5 History hooks).
 * @param router Non-NULL router instance.
 * @param out_cfc_router Non-NULL output receiving borrowed `cfc_router_t *`.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_get_cfc(const cmn_router_t *router,
                                              cfc_router_t **out_cfc_router);

/* --- Predictive Back Gesture Binding (`cfc_predictive_back_t`) --- */

/**
 * @brief Enables and binds a `cfc_predictive_back_t` edge-swipe state machine
 * to `router` for mobile/touch/trackpad back navigation.
 * @param router Non-NULL router instance.
 * @param config Optional threshold/edge/RTL configuration (NULL uses defaults).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_enable_predictive_back(
    cmn_router_t *router, const cfc_predictive_back_config_t *config);

/**
 * @brief Retrieves the bound `cfc_predictive_back_t *` tracker on `router`.
 * @param router Non-NULL router instance.
 * @param out_tracker Non-NULL output receiving borrowed tracker handle.
 * @return CMN_SUCCESS on success, `CMN_ERR_NOT_FOUND` if predictive back has
 * not been enabled, or `CMN_ERR_INVAL`.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_get_predictive_back(
    const cmn_router_t *router, cfc_predictive_back_t **out_tracker);

/**
 * @brief Feeds a native touch/pointer-down event into `router`'s predictive
 * back gesture tracker.
 * @param router Non-NULL router instance with predictive back enabled.
 * @param x_px Horizontal viewport coordinate in pixels.
 * @param y_px Vertical viewport coordinate in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_on_swipe_down(cmn_router_t *router,
                                                    float x_px, float y_px);

/**
 * @brief Feeds a native touch/pointer-move event into `router`'s predictive
 * back gesture tracker.
 * @param router Non-NULL router instance with predictive back enabled.
 * @param x_px Horizontal viewport coordinate in pixels.
 * @param y_px Vertical viewport coordinate in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_on_swipe_move(cmn_router_t *router,
                                                    float x_px, float y_px);

/**
 * @brief Feeds a native touch/pointer-up event into `router`'s predictive back
 * tracker, automatically triggering `cmn_router_back` when committed.
 * @param router Non-NULL router instance with predictive back enabled.
 * @param x_px Final horizontal viewport coordinate in pixels.
 * @param y_px Final vertical viewport coordinate in pixels.
 * @param out_committed Optional output receiving `CMN_TRUE` if back navigation
 * committed (may be NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_on_swipe_up(cmn_router_t *router,
                                                  float x_px, float y_px,
                                                  cmn_bool_t *out_committed);

/**
 * @brief Cancels any active predictive-back swipe gesture on `router`.
 * @param router Non-NULL router instance with predictive back enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_on_swipe_cancel(cmn_router_t *router);

/**
 * @brief Destroys a router instance, unmounting/destroying any active view,
 * predictive-back tracker, and route bindings, and freeing its memory.
 * @param router Pointer to the router instance to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_router_destroy(cmn_router_t **router);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_ROUTER_H */
