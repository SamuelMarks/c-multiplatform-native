/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "cmn/app.h"
#include "cmn/layout.h"
#include "cmn/memory.h"
#include "cmn/router.h"
#include "cmn/string_safe.h"
#include "cmn/widget.h"
/* clang-format on */

/**
 * @file test_router.c
 * @brief Behavioral unit tests for routing, parameter extraction, view
 * mounting, deep linking, route guards, back/forward stack, and predictive back
 * gestures.
 */

/**
 * @brief Captures route parameters passed to `factory_capture_params`.
 */
struct captured_route_params_s {
  size_t count;      /**< Number of parameters received. */
  char p0[64];       /**< First parameter copy. */
  char p1[64];       /**< Second parameter copy. */
  char query[64];    /**< Query parameter copy. */
  char fragment[64]; /**< Fragment copy. */
  int create_widget; /**< 1 = label, 2 = flex, 3 = grid, 4 = bogus widget. */
};

/** @brief Bogus uninitialized widget buffer for mount error testing. */
static char g_bogus_widget_buf[256];

/**
 * @brief Route factory that records extracted route parameters and optionally
 * creates a real widget.
 * @param userdata Pointer to `struct captured_route_params_s` (can be NULL).
 * @param params Array of extracted parameter strings.
 * @param param_count Number of extracted parameters.
 * @param out_widget Output pointer receiving the created view widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e factory_capture_params(void *userdata, const char **params,
                                          size_t param_count,
                                          void **out_widget) {
  struct captured_route_params_s *cap =
      (struct captured_route_params_s *)userdata;
  cmn_error_e rc = CMN_SUCCESS;
  *out_widget = NULL;

  if (cap != NULL) {
    cap->count = param_count;
    if (param_count > 0 && params[0] != NULL) {
      rc = cmn_strcpy_s(cap->p0, sizeof(cap->p0), params[0]);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    if (param_count > 1 && params[1] != NULL) {
      rc = cmn_strcpy_s(cap->p1, sizeof(cap->p1), params[1]);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    if (cap->create_widget == 1) {
      cmn_label_t *lbl = NULL;
      rc = cmn_label_create(&lbl);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      *out_widget = lbl;
    } else if (cap->create_widget == 2) {
      cmn_flex_t *fl = NULL;
      rc = cmn_flex_create(&fl);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      *out_widget = fl;
    } else if (cap->create_widget == 3) {
      cmn_grid_t *gr = NULL;
      rc = cmn_grid_create(&gr);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      *out_widget = gr;
    } else if (cap->create_widget == 4) {
      memset(g_bogus_widget_buf, 0, sizeof(g_bogus_widget_buf));
      *out_widget = g_bogus_widget_buf;
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Request-aware route factory inspecting named/wildcard parameters,
 * query string, and URL fragment.
 * @param req Matched `cfc_route_request_t`.
 * @param userdata Pointer to `struct captured_route_params_s`.
 * @param out_widget Output widget pointer.
 * @return CMN_SUCCESS on success, or error code.
 */
static cmn_error_e factory_capture_request(const cfc_route_request_t *req,
                                           void *userdata, void **out_widget) {
  struct captured_route_params_s *cap =
      (struct captured_route_params_s *)userdata;
  const char *val = NULL;
  cmn_label_t *lbl = NULL;
  cfc_error_e cfc_rc;
  cmn_error_e rc;

  *out_widget = NULL;
  cfc_rc = cfc_route_request_get_param(req, "path", &val);
  if (cfc_rc != CFC_OK && cfc_rc != CFC_ERR_NOT_FOUND) {
    return cmn_error_map_cfc(cfc_rc);
  }
  if (cfc_rc == CFC_OK && val != NULL) {
    rc = cmn_strcpy_s(cap->p0, sizeof(cap->p0), val);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  val = NULL;
  cfc_rc = cfc_route_request_get_query(req, "q", &val);
  if (cfc_rc != CFC_OK && cfc_rc != CFC_ERR_NOT_FOUND) {
    return cmn_error_map_cfc(cfc_rc);
  }
  if (cfc_rc == CFC_OK && val != NULL) {
    rc = cmn_strcpy_s(cap->query, sizeof(cap->query), val);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  val = NULL;
  cfc_rc = cfc_route_request_get_fragment(req, &val);
  if (cfc_rc != CFC_OK && cfc_rc != CFC_ERR_NOT_FOUND) {
    return cmn_error_map_cfc(cfc_rc);
  }
  if (cfc_rc == CFC_OK && val != NULL) {
    rc = cmn_strcpy_s(cap->fragment, sizeof(cap->fragment), val);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  rc = cmn_label_create(&lbl);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_widget = lbl;
  return CMN_SUCCESS;
}

/**
 * @brief Route factory that always fails with `CMN_ERR_IO`.
 * @param userdata Unused user data.
 * @param params Unused parameter array.
 * @param param_count Unused parameter count.
 * @param out_widget Output widget pointer set to NULL.
 * @return CMN_ERR_IO.
 */
static cmn_error_e factory_fail(void *userdata, const char **params,
                                size_t param_count, void **out_widget) {
  if (out_widget != NULL) {
    *out_widget = (param_count > 0 && params != NULL) ? userdata : NULL;
  }
  return CMN_ERR_IO;
}

/**
 * @brief Route guard blocking `/blocked` when `*flag != 0`.
 * @param from_path Origin path.
 * @param to_path Destination path.
 * @param userdata Pointer to `int` block flag.
 * @param out_action Output guard decision.
 * @param redirect_buf Redirect buffer.
 * @param redirect_buf_cap Redirect buffer capacity.
 * @return `CFC_OK`.
 */
static CFC_NO_DISCARD cfc_error_e guard_block_cb(const char *from_path,
                                                 const char *to_path,
                                                 void *userdata,
                                                 cfc_guard_action_e *out_action,
                                                 char *redirect_buf,
                                                 size_t redirect_buf_cap) {
  const int *block = (const int *)userdata;
  if (from_path != NULL && redirect_buf != NULL && redirect_buf_cap > 0) {
    redirect_buf[0] = '\0';
  }
  if (block != NULL && *block != 0 && to_path != NULL &&
      strcmp(to_path, "/blocked") == 0) {
    *out_action = CFC_GUARD_BLOCK;
  } else {
    *out_action = CFC_GUARD_ALLOW;
  }
  return CFC_OK;
}

/**
 * @brief Tests route registration, navigation, view mounting, and view cleanup
 * across transitions.
 * @return Greatest test result code.
 */
TEST test_router_navigation(void) {
  cmn_router_t *router = NULL;
  cmn_vbox_t *container = NULL;
  const char *path = NULL;
  struct captured_route_params_s cap;

  memset(&cap, 0, sizeof(cap));
  cap.create_widget = 1;

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/home", factory_capture_params, &cap));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(router, "/about",
                                             factory_capture_params, &cap));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(router, "/user/:id",
                                             factory_capture_params, &cap));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/fail", factory_fail, NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/home"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/home", path);
  ASSERT_EQ(0u, cap.count);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/user/123"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/user/123", path);
  ASSERT_EQ(1u, cap.count);
  ASSERT_STR_EQ("123", cap.p0);

  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_router_navigate(router, "/unknown"));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_router_navigate(router, "/home/extra"));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_router_navigate(router, "/user/"));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_router_navigate(router, "/user//extra"));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_router_navigate(router, ""));

  ASSERT_EQ(CMN_ERR_IO, cmn_router_navigate(router, "/fail"));

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));

  PASS();
}

/**
 * @brief Tests NULL and uninitialized-handle argument handling across all
 * router functions.
 * @return Greatest test result code.
 */
TEST test_router_nulls(void) {
  cmn_router_t *router = NULL;
  cmn_router_t *dummy = NULL;
  cmn_vbox_t *container = NULL;
  cfc_router_t *raw_cfc = NULL;
  cfc_predictive_back_t *pb = NULL;
  const char *path = NULL;
  void *widget = NULL;
  cmn_bool_t can = CMN_FALSE;

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));
  ASSERT_EQ(CMN_SUCCESS, cmn_calloc(1, 64, (void **)&dummy));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_create(NULL, &router));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_create(container, NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_invoke_positional_factory(NULL, NULL, NULL, &widget));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_invoke_positional_factory(
                               NULL, factory_capture_params, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_invoke_positional_factory(
                               NULL, factory_capture_params, NULL, &widget));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_register(NULL, "/home", factory_capture_params, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_register(dummy, "/home", factory_capture_params, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_register(router, NULL, factory_capture_params, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_register(router, "/home", NULL, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_register_request(
                               NULL, "/r", factory_capture_request, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_register_request(
                               dummy, "/r", factory_capture_request, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_register_request(
                               router, NULL, factory_capture_request, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_register_request(router, "/r", NULL, NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_add_can_activate_guard(NULL, guard_block_cb, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_add_can_activate_guard(dummy, guard_block_cb, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_add_can_activate_guard(router, NULL, NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_add_can_deactivate_guard(NULL, guard_block_cb, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_add_can_deactivate_guard(dummy, guard_block_cb, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_add_can_deactivate_guard(router, NULL, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_navigate(NULL, "/home"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_navigate(dummy, "/home"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_navigate(router, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_back(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_back(dummy));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_forward(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_forward(dummy));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_can_go_back(NULL, &can));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_can_go_back(router, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_can_go_forward(NULL, &can));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_can_go_forward(router, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_current_path(NULL, &path));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_current_path(dummy, &path));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_current_path(router, NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_handle_deep_link(NULL, "app://host/path"));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_router_handle_deep_link(dummy, "app://host/path"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_handle_deep_link(router, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_cfc(NULL, &raw_cfc));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_cfc(dummy, &raw_cfc));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_cfc(router, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_enable_predictive_back(NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_enable_predictive_back(dummy, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_predictive_back(NULL, &pb));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_get_predictive_back(router, NULL));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_router_get_predictive_back(router, &pb));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_down(NULL, 0.0f, 0.0f));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_down(router, 0.0f, 0.0f));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_move(NULL, 0.0f, 0.0f));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_move(router, 0.0f, 0.0f));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_up(NULL, 0.0f, 0.0f, &can));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_up(router, 0.0f, 0.0f, &can));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_cancel(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_on_swipe_cancel(router));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_destroy(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  router = NULL;
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_destroy(&router));

  ASSERT_EQ(CMN_SUCCESS, cmn_free((void **)&dummy));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));
  PASS();
}

/**
 * @brief Tests router dynamic scaling (>32 routes) and deterministic OOM fault
 * injection across `create`, `register`, `register_request`, `navigate`, and
 * `enable_predictive_back`.
 * @return Greatest test result code.
 */
TEST test_router_oom(void) {
  cmn_router_t *router = NULL;
  cmn_vbox_t *container = NULL;
  int i;

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));

  /* OOM at allocation 0 (cmn_router_t) and allocation 1 (cfc_router_t) */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_router_create(container, &router));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 1));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_router_create(container, &router));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));

  /* Unlimited routes (>32) succeed dynamically */
  for (i = 0; i < 40; i++) {
    char path[32];
    ASSERT_EQ(CMN_SUCCESS, cmn_sprintf_s(path, sizeof(path), "/path%d", i));
    ASSERT_EQ(CMN_SUCCESS,
              cmn_router_register(router, path, factory_capture_params, NULL));
  }

  /* OOM on cmn_router_register (alloc 0 = binding, alloc 1 = cfc route) */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_router_register(router, "/oom0", factory_capture_params, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 1));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_router_register(router, "/oom1", factory_capture_params, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  /* OOM on cmn_router_register_request */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_router_register_request(
                               router, "/req0", factory_capture_request, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 1));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_router_register_request(
                               router, "/req1", factory_capture_request, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  /* OOM on cmn_router_enable_predictive_back */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_router_enable_predictive_back(router, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));
  PASS();
}

/**
 * @brief Tests `cmn_router_get_current_path` before any navigation has
 * occurred.
 * @return Greatest test result code.
 */
TEST test_router_get_empty_path(void) {
  cmn_router_t *router = NULL;
  cmn_vbox_t *container = NULL;
  const char *path = NULL;

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("", path);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));
  PASS();
}

/**
 * @brief Tests `cmn_router_handle_deep_link` with host+path, host-only, root
 * scheme, and query/fragment stripping.
 * @return Greatest test result code.
 */
TEST test_router_deep_link(void) {
  cmn_router_t *router = NULL;
  cmn_vbox_t *container = NULL;
  const char *path = NULL;

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/", factory_capture_params, NULL));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/home", factory_capture_params, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(router, "/login",
                                             factory_capture_params, NULL));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_handle_deep_link(router, "app://host/home?foo=bar#sec"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/home", path);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_handle_deep_link(router, "app://login?redirect=1"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/login", path);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_handle_deep_link(router, "app://"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/", path);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_handle_deep_link(router, "/home#top"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/home", path);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "app://host/login"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/login", path);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));
  PASS();
}

/**
 * @brief Tests multi-segment route parameter extraction, >8 parameters, and
 * RFC 3986 percent-decoding.
 * @return Greatest test result code.
 */
TEST test_router_param_matching(void) {
  cmn_router_t *router = NULL;
  cmn_vbox_t *container = NULL;
  struct captured_route_params_s cap;

  memset(&cap, 0, sizeof(cap));

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/org/:org_id/user/:user_id/settings",
                                factory_capture_params, &cap));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/:p1/:p2/:p3/:p4/:p5/:p6/:p7/:p8/:p9",
                                factory_capture_params, &cap));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_navigate(router, "/org/acme%20corp/user/42/settings"));
  ASSERT_EQ(2u, cap.count);
  ASSERT_STR_EQ("acme corp", cap.p0);
  ASSERT_STR_EQ("42", cap.p1);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/1/2/3/4/5/6/7/8/9"));
  ASSERT_EQ(9u, cap.count);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));
  PASS();
}

/**
 * @brief Tests back/forward stack, wildcard/query/fragment request accessors,
 * route guards, window flex/grid layout mounting, mount failure paths, and
 * `cfc_predictive_back_t` swipe gestures.
 * @return Greatest test result code.
 */
TEST test_router_advanced_cfc_and_predictive_back(void) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_router_t *router = NULL;
  cmn_router_t *bad_host_router = NULL;
  cfc_router_t *raw_cfc = NULL;
  cfc_predictive_back_t *pb = NULL;
  cfc_predictive_back_config_t pb_cfg;
  struct captured_route_params_s cap_flex;
  struct captured_route_params_s cap_grid;
  struct captured_route_params_s cap_lbl;
  struct captured_route_params_s cap_req;
  struct captured_route_params_s cap_bogus;
  const char *path = NULL;
  cmn_bool_t can = CMN_FALSE;
  cmn_bool_t committed = CMN_FALSE;
  int block_flag = 1;
  char bogus_host[256];

  memset(&cap_flex, 0, sizeof(cap_flex));
  memset(&cap_grid, 0, sizeof(cap_grid));
  memset(&cap_lbl, 0, sizeof(cap_lbl));
  memset(&cap_req, 0, sizeof(cap_req));
  memset(&cap_bogus, 0, sizeof(cap_bogus));
  memset(bogus_host, 0, sizeof(bogus_host));
  cap_flex.create_widget = 2;
  cap_grid.create_widget = 3;
  cap_lbl.create_widget = 1;
  cap_bogus.create_widget = 4;

  ASSERT_EQ(CMN_SUCCESS, cmn_app_create(&app));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_create(app, &win));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(win, &router));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_cfc(router, &raw_cfc));
  ASSERT(raw_cfc != NULL);

  ASSERT_EQ(
      CMN_SUCCESS,
      cmn_router_register(router, "/flex", factory_capture_params, &cap_flex));
  ASSERT_EQ(
      CMN_SUCCESS,
      cmn_router_register(router, "/grid", factory_capture_params, &cap_grid));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(router, "/label",
                                             factory_capture_params, &cap_lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(router, "/blocked",
                                             factory_capture_params, &cap_lbl));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/bogus", factory_capture_params,
                                &cap_bogus));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register_request(router, "/files/*path",
                                        factory_capture_request, &cap_req));

  /* Route guards */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_add_can_activate_guard(
                             router, guard_block_cb, &block_flag));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_add_can_deactivate_guard(
                             router, guard_block_cb, &block_flag));
  ASSERT_EQ(CMN_ERR_GUARD_BLOCKED, cmn_router_navigate(router, "/blocked"));
  block_flag = 0;
  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/blocked"));

  /* Window flex -> grid -> label -> wildcard request transitions */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/flex"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/grid"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, "/label"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(
                             router, "/files/docs/a%20b.txt?q=hello+world#s2"));
  ASSERT_STR_EQ("docs/a b.txt", cap_req.p0);
  ASSERT_STR_EQ("hello world", cap_req.query);
  ASSERT_STR_EQ("s2", cap_req.fragment);

  /* Invalid view widget kind in mount_cb on isolated router */
  {
    cmn_vbox_t *vb_bad = NULL;
    cmn_router_t *r_bad = NULL;
    ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&vb_bad));
    ASSERT_EQ(CMN_SUCCESS, cmn_router_create(vb_bad, &r_bad));
    ASSERT_EQ(CMN_SUCCESS,
              cmn_router_register(r_bad, "/bogus", factory_capture_params,
                                  &cap_bogus));
    ASSERT_EQ(CMN_ERR_INVAL, cmn_router_navigate(r_bad, "/bogus"));
    ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&r_bad));
    ASSERT(r_bad == NULL);
    ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&vb_bad));
  }

  /* Back and Forward stack navigation */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_can_go_back(router, &can));
  ASSERT_EQ(CMN_TRUE, can);
  ASSERT_EQ(CMN_SUCCESS, cmn_router_can_go_forward(router, &can));
  ASSERT_EQ(CMN_FALSE, can);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_back(router));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/label", path);
  ASSERT_EQ(CMN_SUCCESS, cmn_router_can_go_forward(router, &can));
  ASSERT_EQ(CMN_TRUE, can);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_forward(router));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/files/docs/a%20b.txt", path);

  /* Predictive back edge-swipe gesture driving cmn_router_back */
  memset(&pb_cfg, 0, sizeof(pb_cfg));
  pb_cfg.edge_width_px = 24.0f;
  pb_cfg.screen_width_px = 300.0f;
  pb_cfg.commit_threshold = 0.30f;
  pb_cfg.edge = CFC_SWIPE_EDGE_LEFT;
  pb_cfg.is_rtl = CFC_FALSE;

  ASSERT_EQ(CMN_SUCCESS, cmn_router_enable_predictive_back(router, NULL));
  /* Re-enabling with NULL is a no-op; re-enabling with config reconfigures */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_enable_predictive_back(router, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_enable_predictive_back(router, &pb_cfg));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_predictive_back(router, &pb));
  ASSERT(pb != NULL);

  /* Cancelled swipe */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_down(router, 4.0f, 100.0f));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_move(router, 40.0f, 100.0f));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_cancel(router));

  /* Short swipe below commit threshold (does not commit) */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_down(router, 4.0f, 100.0f));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_on_swipe_up(router, 20.0f, 100.0f, &committed));
  ASSERT_EQ(CMN_FALSE, committed);

  /* Full swipe past commit threshold -> commits cmn_router_back to /label! */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_down(router, 4.0f, 100.0f));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_move(router, 150.0f, 100.0f));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_on_swipe_up(router, 180.0f, 100.0f, &committed));
  ASSERT_EQ(CMN_TRUE, committed);
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/label", path);

  /* Also test NULL out_committed on swipe_up */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_down(router, 4.0f, 100.0f));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_on_swipe_up(router, 180.0f, 100.0f, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &path));
  ASSERT_STR_EQ("/grid", path);

  /* Bogus host container exercises mount_cb & unmount_cb invalid-host paths */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(bogus_host, &bad_host_router));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(bad_host_router, "/lbl",
                                             factory_capture_params, &cap_lbl));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_navigate(bad_host_router, "/lbl"));
  /* Corrupt router->container on an active router to exercise unmount_cb error
   */
  {
    cmn_vbox_t *vb = NULL;
    cmn_router_t *r2 = NULL;
    ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&vb));
    ASSERT_EQ(CMN_SUCCESS, cmn_router_create(vb, &r2));
    ASSERT_EQ(CMN_SUCCESS, cmn_router_register(
                               r2, "/lbl", factory_capture_params, &cap_lbl));
    ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(r2, "/lbl"));
    /* Invalidate vb's magic temporarily to exercise unmount_cb get_kind fail */
    ((uint32_t *)(void *)vb)[0] = 0u;
    ASSERT_EQ(CMN_ERR_INVAL, cmn_router_destroy(&r2));
    /* Restore magic and destroy vb cleanly */
    ((uint32_t *)(void *)vb)[0] = 0x434D4E57u;
    ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&vb));
  }
  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&bad_host_router));
  ASSERT(bad_host_router == NULL);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_destroy(&win));
  ASSERT_EQ(CMN_SUCCESS, cmn_app_destroy(&app));
  PASS();
}

/**
 * @brief Tests arbitrary long paths, malformed percent-encoding, and OOM during
 * `cmn_router_navigate`.
 * @return Greatest test result code.
 */
TEST test_router_navigate_oom(void) {
  cmn_router_t *router = NULL;
  cmn_vbox_t *container = NULL;
  char long_path[300];
  struct captured_route_params_s cap;

  memset(&cap, 0, sizeof(cap));
  cap.create_widget = 1;

  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&container));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(container, &router));

  memset(long_path, 'a', sizeof(long_path) - 1);
  long_path[sizeof(long_path) - 1] = '\0';
  long_path[0] = '/';

  /* Long paths (>256 chars) now succeed dynamically! */
  ASSERT_EQ(CMN_SUCCESS, cmn_router_register(router, long_path,
                                             factory_capture_params, &cap));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_navigate(router, long_path));

  /* Malformed percent encoding returns CMN_ERR_PARSE */
  ASSERT_EQ(CMN_ERR_PARSE, cmn_router_navigate(router, "/bad/%ZZ"));

  /* OOM during navigate */
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_router_navigate(router, long_path));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&container));
  PASS();
}

/**
 * @brief Verifies that a view mount failure cleanly destroys the factory view
 * and rolls back router navigation state without leaking or corrupting state.
 * @return Greatest test result code.
 */
TEST test_router_mount_failure_rollback(void) {
  cmn_router_t *router = NULL;
  cmn_button_t *non_container = NULL;
  const char *cur_path = NULL;
  struct captured_route_params_s cap;

  memset(&cap, 0, sizeof(cap));
  cap.create_widget = 1;

  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&non_container));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_create(non_container, &router));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_router_register(router, "/home", factory_capture_params, &cap));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_router_navigate(router, "/home"));
  ASSERT_EQ(CMN_SUCCESS, cmn_router_get_current_path(router, &cur_path));
  ASSERT_STR_EQ("", cur_path);

  ASSERT_EQ(CMN_SUCCESS, cmn_router_destroy(&router));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&non_container));
  PASS();
}

/**
 * @brief Test suite for router operations.
 */
SUITE(router_suite) {
  RUN_TEST(test_router_navigation);
  RUN_TEST(test_router_nulls);
  RUN_TEST(test_router_oom);
  RUN_TEST(test_router_get_empty_path);
  RUN_TEST(test_router_deep_link);
  RUN_TEST(test_router_param_matching);
  RUN_TEST(test_router_advanced_cfc_and_predictive_back);
  RUN_TEST(test_router_navigate_oom);
  RUN_TEST(test_router_mount_failure_rollback);
}
