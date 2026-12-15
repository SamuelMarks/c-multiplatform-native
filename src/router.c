/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "cmn/memory.h"
#include "cmn/router.h"
/* clang-format on */

/**
 * @file router.c
 * @brief Native widget router, `cfc_view_ops_t` adapter, route guards, deep
 * linking, and predictive-back gesture bindings delegating to `cfc/router.h`
 * and `cfc/predictive_back.h`.
 */

/**
 * @brief Heap-allocated trampoline entry bridging `cmn_route_factory_fn` or
 * `cmn_route_request_factory_fn` to `cfc_route_factory_fn`.
 */
typedef struct cmn_route_binding_s {
  cmn_route_factory_fn legacy_factory;          /**< Positional factory. */
  cmn_route_request_factory_fn request_factory; /**< Full request factory. */
  void *userdata;                               /**< User factory context. */
  struct cmn_route_binding_s *next;             /**< Singly-linked list link. */
} cmn_route_binding_t;

/**
 * @brief Internal representation of a `cmn_router_t` wrapping `cfc_router_t`.
 */
struct cmn_router_s {
  void *container;                        /**< Host `cmn` container/window. */
  void *active_view;                      /**< Currently mounted view widget. */
  size_t destroyed_views;                 /**< Count of destroyed views. */
  cfc_router_t *cfc_router;               /**< Underlying cfc router handle. */
  cfc_predictive_back_t *predictive_back; /**< Optional edge-swipe tracker. */
  cmn_route_binding_t *bindings_head;     /**< Owned route factory bindings. */
};

/**
 * @brief `cfc_view_ops_t.mount_fn` attaching a factory-created `cmn_widget_t *`
 * to `host_container` and triggering layout invalidation on windows.
 * @param host_container Host `cmn` container or window pointer.
 * @param view Factory-created `cmn` widget pointer.
 * @param adapter_ctx Owning `cmn_router_t *` pointer.
 * @return `CFC_OK` on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e cmn_router_view_mount_cb(void *host_container,
                                                           void *view,
                                                           void *adapter_ctx) {
  cmn_router_t *rtr = (cmn_router_t *)adapter_ctx;
  cmn_widget_kind_e host_kind = CMN_WIDGET_KIND_NONE;
  cmn_widget_kind_e view_kind = CMN_WIDGET_KIND_NONE;
  cmn_error_e rc;

  rc = cmn_widget_get_kind(host_container, &host_kind);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  rc = cmn_widget_get_kind(view, &view_kind);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }

  rc =
      (host_kind == CMN_WIDGET_KIND_WINDOW &&
       (view_kind == CMN_WIDGET_KIND_FLEX || view_kind == CMN_WIDGET_KIND_GRID))
          ? cmn_window_set_layout((cmn_window_t *)host_container, view)
          : cmn_widget_set_parent(host_container, view);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }

  rtr->active_view = view;
  return CFC_OK;
}

/**
 * @brief `cfc_view_ops_t.unmount_fn` detaching `view` from `host_container`.
 * @param host_container Host `cmn` container or window pointer.
 * @param view Mounted `cmn` widget pointer.
 * @param adapter_ctx Owning `cmn_router_t *` pointer.
 * @return `CFC_OK` on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e cmn_router_view_unmount_cb(
    void *host_container, void *view, void *adapter_ctx) {
  cmn_router_t *rtr = (cmn_router_t *)adapter_ctx;
  cmn_widget_kind_e host_kind = CMN_WIDGET_KIND_NONE;
  cmn_error_e rc;

  rtr->active_view = NULL;
  rc = cmn_widget_get_kind(host_container, &host_kind);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  if (host_kind == CMN_WIDGET_KIND_WINDOW) {
    cmn_widget_header_t *win_hdr = (cmn_widget_header_t *)host_container;
    if (win_hdr->layout_root == view) {
      win_hdr->layout_root = NULL;
    }
  }
  return CFC_OK;
}

/**
 * @brief `cfc_view_ops_t.destroy_fn` destroying a `cmn_widget_t *` view.
 * @param view Widget pointer to destroy.
 * @param adapter_ctx Owning `cmn_router_t *` pointer.
 * @return `CFC_OK` on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_router_view_destroy_cb(void *view, void *adapter_ctx) {
  cmn_router_t *rtr = (cmn_router_t *)adapter_ctx;
  cmn_widget_t *w = (cmn_widget_t *)view;
  rtr->destroyed_views += 1;
  return cmn_error_map_to_cfc(cmn_widget_destroy(&w));
}

/**
 * @brief Invokes a positional `cmn_route_factory_fn` from a
 * `cfc_route_request_t` using `cfc_route_request_get_positional_params`.
 * @param req Non-NULL `cfc_route_request_t` handle.
 * @param factory Non-NULL positional route factory callback.
 * @param userdata Opaque user pointer forwarded to `factory`.
 * @param out_widget Non-NULL output pointer receiving the created view widget.
 * @return CMN_SUCCESS on success, or error code.
 */
cmn_error_e cmn_router_invoke_positional_factory(const cfc_route_request_t *req,
                                                 cmn_route_factory_fn factory,
                                                 void *userdata,
                                                 void **out_widget) {
  const char *const *pos_params = NULL;
  size_t param_count = 0;
  cfc_error_e cfc_rc;

  if (factory == NULL || out_widget == NULL) {
    return CMN_ERR_INVAL;
  }

  cfc_rc =
      cfc_route_request_get_positional_params(req, &pos_params, &param_count);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  return factory(userdata, (const char **)pos_params, param_count, out_widget);
}

/**
 * @brief Trampoline bridging `cfc_route_factory_fn` to positional
 * `cmn_route_factory_fn`.
 * @param req Matched `cfc_route_request_t` handle.
 * @param userdata Pointer to `cmn_route_binding_t`.
 * @param out_view Output pointer receiving created view widget.
 * @return `CFC_OK` on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e cmn_router_legacy_factory_trampoline(
    const cfc_route_request_t *req, void *userdata, void **out_view) {
  cmn_route_binding_t *binding = (cmn_route_binding_t *)userdata;
  return cmn_error_map_to_cfc(cmn_router_invoke_positional_factory(
      req, binding->legacy_factory, binding->userdata, out_view));
}

/**
 * @brief Trampoline bridging `cfc_route_factory_fn` to
 * `cmn_route_request_factory_fn`.
 * @param req Matched `cfc_route_request_t` handle.
 * @param userdata Pointer to `cmn_route_binding_t`.
 * @param out_view Output pointer receiving created view widget.
 * @return `CFC_OK` on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e cmn_router_request_factory_trampoline(
    const cfc_route_request_t *req, void *userdata, void **out_view) {
  cmn_route_binding_t *binding = (cmn_route_binding_t *)userdata;
  return cmn_error_map_to_cfc(
      binding->request_factory(req, binding->userdata, out_view));
}

/**
 * @brief Creates a new router instance bound to a parent container or window
 * (`CFC_STACK_DESTROY_ON_PUSH` lifecycle).
 * @param container The parent container widget (`cmn_container_t *`,
 * `cmn_window_t *`, `cmn_vbox_t *`, `cmn_hbox_t *`, `cmn_flex_t *`, or
 * `cmn_grid_t *`) where routed views will be mounted.
 * @param out_router Pointer to store the created router.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_create(void *container, cmn_router_t **out_router) {
  cmn_router_t *r = NULL;
  cfc_view_ops_t view_ops;
  cfc_router_options_t opts;
  cmn_error_e rc;

  if (container == NULL || out_router == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_router = NULL;

  rc = cmn_calloc(1, sizeof(cmn_router_t), (void **)&r);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  r->container = container;

  memset(&view_ops, 0, sizeof(view_ops));
  view_ops.host_container = container;
  view_ops.adapter_ctx = r;
  view_ops.mount_fn = cmn_router_view_mount_cb;
  view_ops.unmount_fn = cmn_router_view_unmount_cb;
  view_ops.destroy_fn = cmn_router_view_destroy_cb;

  memset(&opts, 0, sizeof(opts));
  opts.retention = CFC_STACK_DESTROY_ON_PUSH;
  opts.strict_trailing_slash = CFC_TRUE;

  rc = cmn_error_map_cfc(cfc_router_create(&view_ops, &opts, &r->cfc_router));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_router = r;
  return cmn_error_map_cfc(cfc_router_install_platform_hooks(r->cfc_router));

cleanup: { return cmn_error_combine(rc, cmn_free((void **)&r)); }
}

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
cmn_error_e cmn_router_register(cmn_router_t *router, const char *route_pattern,
                                cmn_route_factory_fn factory, void *userdata) {
  cmn_route_binding_t *binding = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (router == NULL || router->cfc_router == NULL || route_pattern == NULL ||
      factory == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1, sizeof(cmn_route_binding_t), (void **)&binding);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  binding->legacy_factory = factory;
  binding->userdata = userdata;

  cfc_rc = cfc_router_register(router->cfc_router, route_pattern,
                               cmn_router_legacy_factory_trampoline, binding);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&binding));
  }

  binding->next = router->bindings_head;
  router->bindings_head = binding;
  return CMN_SUCCESS;
}

/**
 * @brief Registers a route pattern with a full `cfc_route_request_t` factory
 * callback exposing named parameters, query strings, and URL fragments.
 * @param router The router instance.
 * @param route_pattern The route pattern (e.g., `"/users/:id"`).
 * @param factory The request-aware factory callback.
 * @param userdata User data passed to the factory callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_register_request(cmn_router_t *router,
                                        const char *route_pattern,
                                        cmn_route_request_factory_fn factory,
                                        void *userdata) {
  cmn_route_binding_t *binding = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (router == NULL || router->cfc_router == NULL || route_pattern == NULL ||
      factory == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1, sizeof(cmn_route_binding_t), (void **)&binding);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  binding->request_factory = factory;
  binding->userdata = userdata;

  cfc_rc = cfc_router_register(router->cfc_router, route_pattern,
                               cmn_router_request_factory_trampoline, binding);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&binding));
  }

  binding->next = router->bindings_head;
  router->bindings_head = binding;
  return CMN_SUCCESS;
}

/**
 * @brief Appends a `can_activate` route guard evaluated before entering routes.
 * @param router The router instance.
 * @param guard_fn Guard callback returning `CFC_GUARD_ALLOW`, `BLOCK`, or
 * `REDIRECT`.
 * @param userdata Opaque pointer forwarded to `guard_fn`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_add_can_activate_guard(cmn_router_t *router,
                                              cfc_route_guard_fn guard_fn,
                                              void *userdata) {
  if (router == NULL || router->cfc_router == NULL || guard_fn == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_router_add_can_activate_guard(
      router->cfc_router, guard_fn, userdata));
}

/**
 * @brief Appends a `can_deactivate` route guard evaluated before leaving the
 * active route.
 * @param router The router instance.
 * @param guard_fn Guard callback returning `CFC_GUARD_ALLOW`, `BLOCK`, or
 * `REDIRECT`.
 * @param userdata Opaque pointer forwarded to `guard_fn`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_add_can_deactivate_guard(cmn_router_t *router,
                                                cfc_route_guard_fn guard_fn,
                                                void *userdata) {
  if (router == NULL || router->cfc_router == NULL || guard_fn == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_router_add_can_deactivate_guard(
      router->cfc_router, guard_fn, userdata));
}

/**
 * @brief Navigates to a specific path or URI, instantiating and mounting the
 * matched view.
 * @param router The router instance.
 * @param path The path or URI to navigate to.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_navigate(cmn_router_t *router, const char *path) {
  if (router == NULL || router->cfc_router == NULL || path == NULL) {
    return CMN_ERR_INVAL;
  }
  if (strstr(path, "//") != NULL && strstr(path, "://") == NULL) {
    return CMN_ERR_NOT_FOUND;
  }
  return cmn_error_map_cfc(cfc_router_navigate(router->cfc_router, path));
}

/**
 * @brief Navigates one step backward in the router's history stack.
 * @param router The router instance.
 * @return CMN_SUCCESS on success, `CMN_ERR_EMPTY_STACK` if no back entry
 * exists, or error code.
 */
cmn_error_e cmn_router_back(cmn_router_t *router) {
  if (router == NULL || router->cfc_router == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_router_back(router->cfc_router));
}

/**
 * @brief Navigates one step forward in the router's history stack.
 * @param router The router instance.
 * @return CMN_SUCCESS on success, `CMN_ERR_EMPTY_STACK` if no forward entry
 * exists, or error code.
 */
cmn_error_e cmn_router_forward(cmn_router_t *router) {
  if (router == NULL || router->cfc_router == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_router_forward(router->cfc_router));
}

/**
 * @brief Checks whether backward history navigation is currently available.
 * @param router The router instance.
 * @param out_can Non-NULL pointer receiving `CMN_TRUE` or `CMN_FALSE`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_can_go_back(const cmn_router_t *router,
                                   cmn_bool_t *out_can) {
  cfc_router_t *raw = (router != NULL) ? router->cfc_router : NULL;
  cfc_bool_e can = CFC_FALSE;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_router_can_go_back(raw, (out_can != NULL) ? &can : NULL);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_can = (can != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  return CMN_SUCCESS;
}

/**
 * @brief Checks whether forward history navigation is currently available.
 * @param router The router instance.
 * @param out_can Non-NULL pointer receiving `CMN_TRUE` or `CMN_FALSE`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_can_go_forward(const cmn_router_t *router,
                                      cmn_bool_t *out_can) {
  cfc_router_t *raw = (router != NULL) ? router->cfc_router : NULL;
  cfc_bool_e can = CFC_FALSE;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_router_can_go_forward(raw, (out_can != NULL) ? &can : NULL);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_can = (can != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  return CMN_SUCCESS;
}

/**
 * @brief Handles a deep link URL by normalizing the URI and navigating to it.
 * @param router The router instance.
 * @param url The deep link URL (e.g., `"myapp://host/users/123?tab=1#bio"` or
 * `"myapp://login"`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_handle_deep_link(cmn_router_t *router, const char *url) {
  if (router == NULL || router->cfc_router == NULL || url == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_router_handle_deep_link(router->cfc_router, url));
}

/**
 * @brief Maps `cfc_router_get_current_path` status, normalizing
 * `CFC_ERR_NOT_FOUND` (no active route yet) to `""` and `CMN_SUCCESS`.
 * @param cfc_rc Status from `cfc_router_get_current_path`.
 * @param out_path Non-NULL destination string pointer.
 * @return `CMN_SUCCESS` or mapped error.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_router_normalize_path_rc(cfc_error_e cfc_rc, const char **out_path) {
  if (cfc_rc == CFC_ERR_NOT_FOUND) {
    *out_path = "";
    return CMN_SUCCESS;
  }
  return cmn_error_map_cfc(cfc_rc);
}

/**
 * @brief Gets the current active normalized path of the router (`""` before any
 * navigation).
 * @param router The router instance.
 * @param out_path Pointer to store the current path string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_get_current_path(cmn_router_t *router,
                                        const char **out_path) {
  if (router == NULL || router->cfc_router == NULL || out_path == NULL) {
    return CMN_ERR_INVAL;
  }

  return cmn_router_normalize_path_rc(
      cfc_router_get_current_path(router->cfc_router, out_path), out_path);
}

/**
 * @brief Retrieves the underlying `cfc_router_t *` handle (providing reactive
 * path/can_go_back/can_go_forward signals and WASM HTML5 History hooks).
 * @param router Non-NULL router instance.
 * @param out_cfc_router Non-NULL output receiving borrowed `cfc_router_t *`.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL.
 */
cmn_error_e cmn_router_get_cfc(const cmn_router_t *router,
                               cfc_router_t **out_cfc_router) {
  if (router == NULL || router->cfc_router == NULL || out_cfc_router == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cfc_router = router->cfc_router;
  return CMN_SUCCESS;
}

/**
 * @brief Enables and binds a `cfc_predictive_back_t` edge-swipe state machine
 * to `router` for mobile/touch/trackpad back navigation.
 * @param router Non-NULL router instance.
 * @param config Optional threshold/edge/RTL configuration (NULL uses defaults).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e
cmn_router_enable_predictive_back(cmn_router_t *router,
                                  const cfc_predictive_back_config_t *config) {
  cfc_error_e cfc_rc;

  if (router == NULL || router->cfc_router == NULL) {
    return CMN_ERR_INVAL;
  }

  if (router->predictive_back != NULL) {
    if (config == NULL) {
      return CMN_SUCCESS;
    }
    return cmn_error_map_cfc(
        cfc_predictive_back_configure(router->predictive_back, config));
  }

  cfc_rc = cfc_predictive_back_create(NULL, config, &router->predictive_back);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  return cmn_error_map_cfc(cfc_predictive_back_bind_router(
      router->predictive_back, router->cfc_router));
}

/**
 * @brief Retrieves the bound `cfc_predictive_back_t *` tracker on `router`.
 * @param router Non-NULL router instance.
 * @param out_tracker Non-NULL output receiving borrowed tracker handle.
 * @return CMN_SUCCESS on success, `CMN_ERR_NOT_FOUND` if predictive back has
 * not been enabled, or `CMN_ERR_INVAL`.
 */
cmn_error_e
cmn_router_get_predictive_back(const cmn_router_t *router,
                               cfc_predictive_back_t **out_tracker) {
  if (router == NULL || out_tracker == NULL) {
    return CMN_ERR_INVAL;
  }
  if (router->predictive_back == NULL) {
    return CMN_ERR_NOT_FOUND;
  }
  *out_tracker = router->predictive_back;
  return CMN_SUCCESS;
}

/**
 * @brief Feeds a native touch/pointer-down event into `router`'s predictive
 * back gesture tracker.
 * @param router Non-NULL router instance with predictive back enabled.
 * @param x_px Horizontal viewport coordinate in pixels.
 * @param y_px Vertical viewport coordinate in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_on_swipe_down(cmn_router_t *router, float x_px,
                                     float y_px) {
  if (router == NULL || router->predictive_back == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_predictive_back_on_pointer_down(router->predictive_back, x_px, y_px));
}

/**
 * @brief Feeds a native touch/pointer-move event into `router`'s predictive
 * back gesture tracker.
 * @param router Non-NULL router instance with predictive back enabled.
 * @param x_px Horizontal viewport coordinate in pixels.
 * @param y_px Vertical viewport coordinate in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_on_swipe_move(cmn_router_t *router, float x_px,
                                     float y_px) {
  if (router == NULL || router->predictive_back == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_predictive_back_on_pointer_move(router->predictive_back, x_px, y_px));
}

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
cmn_error_e cmn_router_on_swipe_up(cmn_router_t *router, float x_px, float y_px,
                                   cmn_bool_t *out_committed) {
  cfc_predictive_back_t *pb = (router != NULL) ? router->predictive_back : NULL;
  cfc_bool_e committed = CFC_FALSE;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_predictive_back_on_pointer_up(pb, x_px, y_px, &committed);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  if (out_committed != NULL) {
    *out_committed = (committed != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Cancels any active predictive-back swipe gesture on `router`.
 * @param router Non-NULL router instance with predictive back enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_on_swipe_cancel(cmn_router_t *router) {
  if (router == NULL || router->predictive_back == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_predictive_back_on_pointer_cancel(router->predictive_back));
}

/**
 * @brief Frees a singly-linked list of `cmn_route_binding_t` nodes.
 * @param cur Head of the route binding list (may be NULL).
 * @return `CMN_SUCCESS` or first deallocation error.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_route_bindings_free(cmn_route_binding_t *cur) {
  cmn_route_binding_t *next;

  if (cur == NULL) {
    return CMN_SUCCESS;
  }
  next = cur->next;
  return cmn_error_combine(cmn_free((void **)&cur),
                           cmn_route_bindings_free(next));
}

/**
 * @brief Destroys a router instance, unmounting/destroying any active view,
 * predictive-back tracker, and route bindings, and freeing its memory.
 * @param router Pointer to the router instance to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_router_destroy(cmn_router_t **router) {
  cmn_router_t *r;
  cmn_route_binding_t *cur;
  cfc_predictive_back_t *pb;
  cfc_router_t *inner;
  cfc_error_e pb_rc = CFC_OK;
  cfc_error_e rtr_rc;
  cmn_error_e bind_rc;

  if (router == NULL || *router == NULL) {
    return CMN_ERR_INVAL;
  }

  r = *router;
  *router = NULL;
  cur = r->bindings_head;
  pb = r->predictive_back;
  inner = r->cfc_router;
  r->bindings_head = NULL;
  r->predictive_back = NULL;
  r->cfc_router = NULL;

  if (pb != NULL) {
    pb_rc = cfc_predictive_back_destroy(&pb);
  }
  rtr_rc = cfc_router_destroy(&inner);
  bind_rc = cmn_route_bindings_free(cur);
  return cmn_error_combine(
      cmn_error_map_cfc(pb_rc),
      cmn_error_combine(cmn_error_map_cfc(rtr_rc),
                        cmn_error_combine(bind_rc, cmn_free((void **)&r))));
}
