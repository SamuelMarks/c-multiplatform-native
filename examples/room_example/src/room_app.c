/* clang-format off */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "room_app.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
/* clang-format on */

/**
 * @file room_app.c
 * @brief Implementation of the Room ORM example workflow demonstrating live
 * reactive paging table bindings, offline-first `cfc_room_sync` with `cdd-c`
 * struct<->JSON codecs, and responsive Flexbox/Grid layout.
 */

/**
 * @brief Scoped resource bundle for deterministic cleanup in
 * `room_example_run`.
 */
typedef struct room_example_ctx_s {
  cmn_room_db_t *db;                  /**< Room SQLite database handle. */
  cmn_room_dao_t *dao;                /**< Task entity DAO handle. */
  cmn_room_sync_t *sync;              /**< Offline-first sync engine handle. */
  cmn_room_paging_t *paging;          /**< Paginated DataSource bridge. */
  cmn_room_widget_binding_t *binding; /**< Reactive table view binding. */
  cmn_tableview_t *tableview;         /**< Bound native table view widget. */
  cmn_grid_t *grid;                   /**< Responsive CSS Grid container. */
  cmn_flex_t *row_flex;               /**< Responsive Flexbox row container. */
  cmn_label_t *lbl_id;                /**< Task ID label widget. */
  cmn_label_t *lbl_title;             /**< Task title label widget. */
  char *serialized_json;              /**< Heap JSON string from `cdd-c`. */
  struct task_s task_out;             /**< Hydrated task entity struct. */
  struct HttpClient http_client;      /**< Transport client for `sync`. */
  int http_inited;                    /**< Non-zero after `http_client_init`. */
  const c_orm_table_meta_t *meta;     /**< Borrowed table metadata pointer. */
} room_example_ctx_t;

/**
 * @brief Maps a `c_abstract_http_error_t` status code into `cmn_error_e` via
 * `cfc_error_from_http`.
 * @param http_err Error code returned by `c-abstract-http`.
 * @return Corresponding `cmn_error_e` status code.
 */
static CMN_NO_DISCARD cmn_error_e
map_http_error(c_abstract_http_error_t http_err) {
  cfc_error_e cfc_err = CFC_ERR_NETWORK;
  cfc_error_e map_rc = cfc_error_from_http((int)http_err, 0, &cfc_err);
  if (map_rc != CFC_OK) {
    return cmn_error_map_cfc(map_rc);
  }
  return cmn_error_map_cfc(cfc_err);
}

/**
 * @brief Initializes `client` via `http_client_init` and maps its status into
 * `cmn_error_e`.
 * @param client `HttpClient` pointer to initialize.
 * @return `CMN_SUCCESS` on success, `CMN_ERR_NOMEM` on OOM, or
 * `CMN_ERR_NETWORK`.
 */
static CMN_NO_DISCARD cmn_error_e
room_example_http_init_map(struct HttpClient *client) {
  c_abstract_http_error_t hrc = http_client_init(client);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    return map_http_error(hrc);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Releases `client` via `http_client_free` and maps its status into
 * `cmn_error_e`.
 * @param client Initialized `HttpClient` pointer to tear down.
 * @return `CMN_SUCCESS` on success, or mapped `cmn_error_e` on failure.
 */
static CMN_NO_DISCARD cmn_error_e
room_example_http_free_map(struct HttpClient *client) {
  c_abstract_http_error_t hrc = http_client_free(client);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    return map_http_error(hrc);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Mock `c-abstract-http` transport accepting `HTTP_POST` outbox pushes
 * (`201 Created`) and returning a `cdd-c` JSON delta array on `HTTP_GET`.
 * @param transport Unused transport context pointer.
 * @param req Outgoing HTTP request from `cfc_room_sync`.
 * @param out_res Output receiving heap-allocated `struct HttpResponse *`.
 * @return `C_ABSTRACT_HTTP_SUCCESS` on success, error code otherwise.
 */
static c_abstract_http_error_t
room_example_http_send(struct HttpTransportContext *transport,
                       const struct HttpRequest *req,
                       struct HttpResponse **out_res) {
  static const char *k_pull_json =
      "[{\"id\":2,\"title\":\"Synced via cdd-c JSON\"}]";
  struct HttpResponse *res = NULL;
  size_t len;
  c_abstract_http_error_t hrc;
  cmn_error_e mrc;

  if (req == NULL || out_res == NULL ||
      (transport != NULL && req->url == NULL)) {
    return C_ABSTRACT_HTTP_ERR_INVAL;
  }
  mrc = cmn_calloc(1u, sizeof(struct HttpResponse), (void **)&res);
  if (mrc != CMN_SUCCESS) {
    return (c_abstract_http_error_t)((int)C_ABSTRACT_HTTP_ERR_NOMEM +
                                     ((int)mrc * 0));
  }
  hrc = http_response_init(res);
  if (hrc != C_ABSTRACT_HTTP_SUCCESS) {
    cmn_error_e free_rc = cmn_free((void **)&res);
    return (free_rc != CMN_SUCCESS) ? C_ABSTRACT_HTTP_ERR_NOMEM : hrc;
  }
  if (req->method == HTTP_POST) {
    res->status_code = 201;
  } else {
    res->status_code = 200;
    len = strlen(k_pull_json);
    mrc = cmn_malloc(len + 1u, &res->body);
    if (mrc != CMN_SUCCESS) {
      c_abstract_http_error_t fr = http_response_free(res);
      cmn_error_e free_rc = cmn_free((void **)&res);
      return (fr != C_ABSTRACT_HTTP_SUCCESS)
                 ? fr
                 : (c_abstract_http_error_t)((int)C_ABSTRACT_HTTP_ERR_NOMEM +
                                             (((int)mrc + (int)free_rc) * 0));
    }
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
    if (memcpy_s(res->body, len + 1u, k_pull_json, len + 1u) != 0) {
      c_abstract_http_error_t fr = http_response_free(res);
      cmn_error_e free_rc = cmn_free((void **)&res);
      return (fr != C_ABSTRACT_HTTP_SUCCESS)
                 ? fr
                 : (c_abstract_http_error_t)((int)C_ABSTRACT_HTTP_ERR_INVAL +
                                             ((int)free_rc * 0));
    }
#else
    memcpy(res->body, k_pull_json, len + 1u);
#endif
    res->body_len = len;
  }
  *out_res = res;
  return C_ABSTRACT_HTTP_SUCCESS;
}

/**
 * @brief Final cleanup stage closing `db` after `dao` teardown completes.
 * @param ctx Resource bundle to tear down.
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return Combined teardown error status.
 */
static CMN_NO_DISCARD cmn_error_e room_example_cleanup_only_db_destroy(
    room_example_ctx_t *ctx, cmn_error_e prev_rc) {
  if (ctx->db != NULL) {
    return cmn_error_combine(prev_rc, cmn_room_db_destroy(&ctx->db));
  }
  return prev_rc;
}

/**
 * @brief Cleanup stage destroying `dao` before `db` in strict order.
 * @param ctx Resource bundle to tear down.
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return Combined teardown error status.
 */
static CMN_NO_DISCARD cmn_error_e
room_example_cleanup_db_destroy(room_example_ctx_t *ctx, cmn_error_e prev_rc) {
  return room_example_cleanup_only_db_destroy(
      ctx, cmn_error_combine(prev_rc, ctx->dao != NULL
                                          ? cmn_room_dao_destroy(&ctx->dao)
                                          : CMN_SUCCESS));
}

/**
 * @brief Intermediate cleanup stage destroying widgets and layout containers.
 * @param ctx Resource bundle to tear down.
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return Combined teardown error status.
 */
static CMN_NO_DISCARD cmn_error_e
room_example_cleanup_ui_destroy(room_example_ctx_t *ctx, cmn_error_e prev_rc) {
  return room_example_cleanup_db_destroy(
      ctx, cmn_error_combine(
               prev_rc,
               cmn_error_combine(
                   ctx->lbl_title != NULL ? cmn_label_destroy(&ctx->lbl_title)
                                          : CMN_SUCCESS,
                   cmn_error_combine(
                       ctx->lbl_id != NULL ? cmn_label_destroy(&ctx->lbl_id)
                                           : CMN_SUCCESS,
                       cmn_error_combine(
                           ctx->tableview != NULL
                               ? cmn_tableview_destroy(&ctx->tableview)
                               : CMN_SUCCESS,
                           cmn_error_combine(
                               ctx->row_flex != NULL
                                   ? cmn_flex_destroy(&ctx->row_flex)
                                   : CMN_SUCCESS,
                               ctx->grid != NULL ? cmn_grid_destroy(&ctx->grid)
                                                 : CMN_SUCCESS))))));
}

/**
 * @brief Intermediate cleanup stage releasing `http_client` after `sync` is
 * destroyed.
 * @param ctx Resource bundle to tear down.
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return Combined teardown error status.
 */
static CMN_NO_DISCARD cmn_error_e room_example_cleanup_http_destroy(
    room_example_ctx_t *ctx, cmn_error_e prev_rc) {
  if (ctx->http_inited != 0) {
    ctx->http_inited = 0;
    return room_example_cleanup_ui_destroy(
        ctx, cmn_error_combine(prev_rc,
                               room_example_http_free_map(&ctx->http_client)));
  }
  return room_example_cleanup_ui_destroy(ctx, prev_rc);
}

/**
 * @brief Intermediate cleanup stage destroying `paging` and `sync` before DAO.
 * @param ctx Resource bundle to tear down.
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return Combined teardown error status.
 */
static CMN_NO_DISCARD cmn_error_e room_example_cleanup_room_destroy(
    room_example_ctx_t *ctx, cmn_error_e prev_rc) {
  return room_example_cleanup_http_destroy(
      ctx, cmn_error_combine(
               prev_rc,
               cmn_error_combine(
                   ctx->paging != NULL ? cmn_room_paging_destroy(&ctx->paging)
                                       : CMN_SUCCESS,
                   ctx->sync != NULL ? cmn_room_sync_destroy(&ctx->sync)
                                     : CMN_SUCCESS)));
}

/**
 * @brief Releases all allocated resources inside `ctx` in reverse order while
 * preserving `prev_rc`.
 * @param ctx Resource bundle to tear down.
 * @param prev_rc Primary error status to preserve if non-OK.
 * @return Earliest non-OK `cmn_error_e`, or `CMN_SUCCESS`.
 */
static CMN_NO_DISCARD cmn_error_e
room_example_cleanup_destroy(room_example_ctx_t *ctx, cmn_error_e prev_rc) {
  return room_example_cleanup_room_destroy(
      ctx,
      cmn_error_combine(
          prev_rc,
          cmn_error_combine(
              ctx->serialized_json != NULL
                  ? cmn_free((void **)&ctx->serialized_json)
                  : CMN_SUCCESS,
              cmn_error_combine(
                  (ctx->task_out.title != NULL && ctx->meta != NULL)
                      ? cmn_room_entity_free_fields(ctx->meta, &ctx->task_out)
                      : CMN_SUCCESS,
                  ctx->binding != NULL
                      ? cmn_room_widget_binding_destroy(&ctx->binding)
                      : CMN_SUCCESS))));
}

/**
 * @brief Executes the Room ORM example workflow (create table, bind reactive
 * paginated `cmn_tableview_t`, insert local task, serialize via `cdd-c` JSON,
 * run offline-first `cmn_room_sync_run`, query task by ID, and compute
 * responsive CSS Grid and Flexbox layout).
 * @param out_found_id Non-NULL output pointer receiving the queried task ID.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e room_example_run(int32_t *out_found_id) {
  room_example_ctx_t ctx;
  c_orm_table_meta_t meta;
  c_orm_column_meta_t cols[2];
  cfc_room_sync_config_t sync_cfg;
  cfc_data_source_t *ds = NULL;
  cmn_grid_track_t grid_cols[1];
  cmn_edges_t pad = {12, 16, 12, 16};
  cmn_flex_item_style_t grow_style;
  struct task_s task_in;
  char task_title_buf[] = "Implement Room in C89";
  char id_buf[32];
  uint32_t row_count = 0u;
  cmn_error_e rc;

  if (out_found_id == NULL) {
    return CMN_ERR_INVAL;
  }

  memset(&ctx, 0, sizeof(ctx));
  memset(&meta, 0, sizeof(meta));
  memset(cols, 0, sizeof(cols));
  memset(&sync_cfg, 0, sizeof(sync_cfg));
  memset(grid_cols, 0, sizeof(grid_cols));
  memset(&task_in, 0, sizeof(task_in));

  cols[0].name = "id";
  cols[0].type = C_ORM_TYPE_INT32;
  cols[0].offset = offsetof(struct task_s, id);
  cols[0].is_pk = 1;

  cols[1].name = "title";
  cols[1].type = C_ORM_TYPE_STRING;
  cols[1].offset = offsetof(struct task_s, title);

  meta.name = "tasks";
  meta.columns = cols;
  meta.num_columns = 2u;
  meta.struct_size = sizeof(struct task_s);
  meta.query_insert = "INSERT INTO tasks (id, title) VALUES (?, ?)";
  meta.query_update = "UPDATE tasks SET id = ?, title = ? WHERE id = ?";
  meta.query_delete_by_pk = "DELETE FROM tasks WHERE id = ?";
  meta.query_select_by_pk = "SELECT id, title FROM tasks WHERE id = ?";
  meta.query_select_all = "SELECT id, title FROM tasks ORDER BY id ASC";
  ctx.meta = &meta;

  rc = cmn_room_db_create(":memory:", &ctx.db);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_room_db_execute(
      ctx.db, "CREATE TABLE tasks (id INTEGER PRIMARY KEY, title TEXT)");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_room_dao_create(ctx.db, &meta, &ctx.dao);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_tableview_create(&ctx.tableview);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_room_paging_create(ctx.dao, 10u, &ds, &ctx.paging);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_room_paging_bind_tableview(ctx.paging, ctx.tableview, NULL, NULL,
                                      &ctx.binding);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = room_example_http_init_map(&ctx.http_client);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  ctx.http_inited = 1;
  ctx.http_client.send = room_example_http_send;
  sync_cfg.http_client = &ctx.http_client;
  sync_cfg.collection_url = "https://api.example.com/v1/tasks";
  sync_cfg.conflict_policy = CFC_CONFLICT_SERVER_WINS;

  rc = cmn_room_sync_create(ctx.dao, &sync_cfg, &ctx.sync);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  task_in.id = 1;
  task_in.title = task_title_buf;
  rc = cmn_room_dao_insert(ctx.dao, &task_in);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_room_json_entity_to_string(&meta, NULL, &task_in,
                                      &ctx.serialized_json);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_room_sync_run(ctx.sync);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_tableview_get_row_count(ctx.tableview, &row_count);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  if (row_count != 2u) {
    rc = CMN_ERR_DB;
    goto cleanup;
  }

  rc = cmn_room_dao_find_by_id_int32(ctx.dao, 1, &ctx.task_out);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_grid_create(&ctx.grid);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  grid_cols[0].unit = CMN_GRID_UNIT_FR;
  grid_cols[0].value = 1.0f;
  rc = cmn_grid_set_columns(ctx.grid, grid_cols, 1u);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_set_gap(ctx.grid, 8, 8);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_set_padding(ctx.grid, pad);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_add_breakpoint(ctx.grid, 360, 1u);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_flex_create(&ctx.row_flex);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_set_direction(ctx.row_flex, CMN_FLEX_ROW);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_set_gap(ctx.row_flex, 8, 12);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_add_breakpoint(ctx.row_flex, 360, CMN_FLEX_COLUMN,
                               CMN_FLEX_NOWRAP);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_label_create(&ctx.lbl_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_sprintf_s(id_buf, sizeof(id_buf), "#" CMN_INT32_FMT,
                     (int)ctx.task_out.id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_set_text(ctx.lbl_id, id_buf);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_label_create(&ctx.lbl_title);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_set_text(ctx.lbl_title,
                          ctx.task_out.title != NULL ? ctx.task_out.title : "");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_flex_add_child(ctx.row_flex, ctx.lbl_id, NULL);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_item_style_init(&grow_style);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  grow_style.flex_grow = 1.0f;
  rc = cmn_flex_add_child(ctx.row_flex, ctx.lbl_title, &grow_style);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_add_child(ctx.grid, ctx.row_flex, NULL);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_add_child(ctx.grid, ctx.tableview, NULL);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_compute_layout(ctx.grid, 480, 240);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_found_id = ctx.task_out.id;
  rc = CMN_SUCCESS;

cleanup: { return room_example_cleanup_destroy(&ctx, rc); }
}
