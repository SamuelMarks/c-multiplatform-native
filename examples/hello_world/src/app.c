/* clang-format off */
#include "app.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include <stdio.h>
/* clang-format on */

/**
 * @file app.c
 * @brief Implementation of the Hello World 3-row native GUI counter app.
 */

/**
 * @brief Callback invoked when the "Click Me!" button is clicked.
 * @param userdata Pointer to `hello_world_app_t`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e handle_button_click(void *userdata) {
  hello_world_app_t *ctx = (hello_world_app_t *)userdata;
  char buf[256];
  cmn_error_e rc;

  ctx->click_count++;
  rc = cmn_sprintf_s(buf, sizeof(buf), "Button click (" CMN_UINT32_FMT ")\n",
                     ctx->click_count);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_textview_append_text(ctx->textview, buf);
}

/**
 * @brief Preserves the first non-success `cmn_error_e` during teardown.
 * @param cur Previously accumulated status code.
 * @param next Newly observed status code.
 * @return `cur` if non-success, otherwise `next`.
 */
static CMN_NO_DISCARD cmn_error_e combine_teardown_destroy(cmn_error_e cur,
                                                           cmn_error_e next) {
  return (cur != CMN_SUCCESS) ? cur : next;
}

/**
 * @brief Releases any partially allocated fields of `ctx` and `ctx` itself.
 * @param ctx_ptr Non-NULL address of `hello_world_app_t *`.
 * @return First non-success teardown error, or `CMN_SUCCESS`.
 */
static cmn_error_e hello_world_ctx_free(hello_world_app_t **ctx_ptr) {
  hello_world_app_t *ctx = *ctx_ptr;
  cmn_error_e acc = CMN_SUCCESS;

  *ctx_ptr = NULL;
  if (ctx->textview != NULL) {
    acc = combine_teardown_destroy(acc, cmn_textview_destroy(&ctx->textview));
  }
  if (ctx->button != NULL) {
    acc = combine_teardown_destroy(acc, cmn_button_destroy(&ctx->button));
  }
  if (ctx->label != NULL) {
    acc = combine_teardown_destroy(acc, cmn_label_destroy(&ctx->label));
  }
  if (ctx->flex != NULL) {
    acc = combine_teardown_destroy(acc, cmn_flex_destroy(&ctx->flex));
  }
  if (ctx->window != NULL) {
    acc = combine_teardown_destroy(acc, cmn_window_destroy(&ctx->window));
  }
  if (ctx->app != NULL) {
    acc = combine_teardown_destroy(acc, cmn_app_destroy(&ctx->app));
  }
  acc = combine_teardown_destroy(acc, cmn_free((void **)&ctx));
  return acc;
}

/**
 * @brief Initializes the hello world application.
 * @param out_app Pointer to receive the initialized app context.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e hello_world_app_init(hello_world_app_t **out_app) {
  hello_world_app_t *ctx = NULL;
  cmn_edges_t pad = {16, 20, 16, 20};
  cmn_rect_t lbl_bounds = {0, 0, 400, 26};
  cmn_rect_t btn_bounds = {0, 0, 160, 32};
  cmn_rect_t tv_bounds = {0, 0, 400, 140};
  cmn_flex_item_style_t tv_style;
  cmn_error_e rc;

  if (out_app == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1, sizeof(hello_world_app_t), (void **)&ctx);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_app_create(&ctx->app);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_window_create(ctx->app, &ctx->window);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_set_title(ctx->window, "Hello World");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_flex_create(&ctx->flex);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_set_direction(ctx->flex, CMN_FLEX_COLUMN);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_set_gap(ctx->flex, 12, 12);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_set_padding(ctx->flex, pad);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc =
      cmn_flex_add_breakpoint(ctx->flex, 360, CMN_FLEX_COLUMN, CMN_FLEX_NOWRAP);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_label_create(&ctx->label);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_set_text(ctx->label, "Hello!, I'm a label");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_widget_set_bounds(ctx->label, lbl_bounds);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_button_create(&ctx->button);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_set_text(ctx->button, "Click Me!");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_set_on_click(ctx->button, handle_button_click, ctx);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_widget_set_bounds(ctx->button, btn_bounds);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_textview_create(&ctx->textview);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_widget_set_bounds(ctx->textview, tv_bounds);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_flex_add_child(ctx->flex, ctx->label, NULL);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_add_child(ctx->flex, ctx->button, NULL);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_item_style_init(&tv_style);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  tv_style.flex_grow = 1.0f;
  tv_style.flex_basis = 140;
  tv_style.min_height = 80;
  rc = cmn_flex_add_child(ctx->flex, ctx->textview, &tv_style);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_set_layout(ctx->window, ctx->flex);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_set_size(ctx->window, 480, 360);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_show(ctx->window);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_app = ctx;
  return CMN_SUCCESS;

cleanup:
  *out_app = NULL;
  return cmn_error_combine(rc, hello_world_ctx_free(&ctx));
}

/**
 * @brief Runs the hello world application.
 * @param app The initialized app context.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e hello_world_app_run(hello_world_app_t *app) {
  if (app == NULL || app->app == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_app_run(app->app);
}

/**
 * @brief Tears down the hello world application.
 * @param app The app context pointer to free.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e hello_world_app_destroy(hello_world_app_t **app) {
  if (app == NULL || *app == NULL) {
    return CMN_ERR_INVAL;
  }
  return hello_world_ctx_free(app);
}
