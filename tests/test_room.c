/* clang-format off */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "greatest.h"
#include "cmn/error.h"
#include "cmn/memory.h"
#include "cmn/room.h"
#include "cmn/string_safe.h"
#include "cmn/widget.h"
#include "cfc/signals.h"
/* clang-format on */

/**
 * @file test_room.c
 * @brief Behavioral unit tests for Room ORM CRUD, transactions, invalidation,
 * cdd-c JSON offline synchronization, paging DataSource, and native widget
 * bindings.
 */

/**
 * @brief Test entity structure mapped to `test_table`.
 */
struct test_entity_s {
  int32_t id;           /**< Primary key ID. */
  char *name;           /**< Entity name string. */
  unsigned char active; /**< Boolean status flag. */
  double score;         /**< Numeric score testing fallback cell formatting. */
};

/**
 * @brief Flat integer-only entity structure used by observed signal tests.
 */
struct flat_entity_s {
  int32_t id;    /**< Primary key ID. */
  int32_t count; /**< Flat integer counter column. */
};

/**
 * @brief Helper allocating a valid `c-abstract-http` `HttpResponse` with an
 * optional UTF-8 JSON body.
 * @param status_code HTTP status code to assign.
 * @param json_body Optional JSON response payload (may be NULL).
 * @param out_res Output receiving heap-allocated `struct HttpResponse *`.
 * @return `C_ABSTRACT_HTTP_SUCCESS` on success, error code otherwise.
 */
static c_abstract_http_error_t
alloc_mock_http_response(int status_code, const char *json_body,
                         struct HttpResponse **out_res) {
  struct HttpResponse *res = NULL;
  c_abstract_http_error_t init_rc;
  cmn_error_e mrc;

  mrc = cmn_calloc(1u, sizeof(struct HttpResponse), (void **)&res);
  if (mrc != CMN_SUCCESS) {
    return (c_abstract_http_error_t)((int)C_ABSTRACT_HTTP_ERR_NOMEM +
                                     ((int)mrc * 0));
  }
  init_rc = http_response_init(res);
  if (init_rc != C_ABSTRACT_HTTP_SUCCESS) {
    cmn_error_e free_rc = cmn_free((void **)&res);
    return (free_rc != CMN_SUCCESS) ? C_ABSTRACT_HTTP_ERR_NOMEM : init_rc;
  }
  res->status_code = status_code;
  if (json_body != NULL) {
    size_t len = strlen(json_body);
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
    if (memcpy_s(res->body, len + 1u, json_body, len + 1u) != 0) {
      c_abstract_http_error_t fr = http_response_free(res);
      cmn_error_e free_rc = cmn_free((void **)&res);
      return (fr != C_ABSTRACT_HTTP_SUCCESS)
                 ? fr
                 : (c_abstract_http_error_t)((int)C_ABSTRACT_HTTP_ERR_INVAL +
                                             ((int)free_rc * 0));
    }
#else
    memcpy(res->body, json_body, len + 1u);
#endif
    res->body_len = len;
  }
  *out_res = res;
  return C_ABSTRACT_HTTP_SUCCESS;
}

/**
 * @brief Mock HTTP transport handling `HTTP_POST` (`201`) and `HTTP_GET`
 * (`200` with a `cdd-c` JSON delta array).
 * @param ctx Counter pointer incremented on each request.
 * @param req HTTP request structure.
 * @param res Output HTTP response pointer.
 * @return `C_ABSTRACT_HTTP_SUCCESS` on success.
 */
static c_abstract_http_error_t
mock_http_send_ok(struct HttpTransportContext *ctx,
                  const struct HttpRequest *req, struct HttpResponse **res) {
  int *called = (int *)(void *)ctx;
  if (called != NULL && req != NULL) {
    (*called)++;
  }
  if (req != NULL && req->method == HTTP_POST) {
    return alloc_mock_http_response(201, NULL, res);
  }
  return alloc_mock_http_response(200, "[{\"id\":77,\"name\":\"Remote Jane\"}]",
                                  res);
}

/**
 * @brief Mock HTTP transport returning status 500.
 * @param ctx Unused context pointer.
 * @param req Unused HTTP request.
 * @param res Output HTTP response pointer populated with status 500.
 * @return `C_ABSTRACT_HTTP_SUCCESS`.
 */
static c_abstract_http_error_t
mock_http_send_500(struct HttpTransportContext *ctx,
                   const struct HttpRequest *req, struct HttpResponse **res) {
  if (res == NULL || (ctx != NULL && req == NULL)) {
    return C_ABSTRACT_HTTP_ERR_INVAL;
  }
  return alloc_mock_http_response(500, NULL, res);
}

/**
 * @brief Mock HTTP transport failing at the transport layer.
 * @param ctx Unused context pointer.
 * @param req Unused HTTP request.
 * @param res Output HTTP response pointer set to NULL.
 * @return Non-zero transport error.
 */
static c_abstract_http_error_t
mock_http_send_err(struct HttpTransportContext *ctx,
                   const struct HttpRequest *req, struct HttpResponse **res) {
  if (res != NULL) {
    *res = NULL;
  }
  if (ctx != NULL || req == NULL) {
    return C_ABSTRACT_HTTP_ERR_INVAL;
  }
  return C_ABSTRACT_HTTP_ERR_IO;
}

/**
 * @brief Custom cell formatter callback used in widget binding tests.
 * @param meta Entity table metadata.
 * @param entity Hydrated `flat_entity_s` pointer.
 * @param col_index Column index.
 * @param userdata Mode flag (`int *`: `0` = normal, `1` = error, `2` =
 * overflow).
 * @param out_buf Destination cell buffer.
 * @param buf_cap Capacity of `out_buf`.
 * @return CMN_SUCCESS or injected test failure.
 */
static cmn_error_e custom_cell_formatter(const c_orm_table_meta_t *meta,
                                         const void *entity, size_t col_index,
                                         void *userdata, char *out_buf,
                                         size_t buf_cap) {
  const struct flat_entity_s *fe = (const struct flat_entity_s *)entity;
  const int *mode = (const int *)userdata;

  if (meta == NULL) {
    return CMN_ERR_INVAL;
  }
  if (mode != NULL && *mode == 1) {
    return CMN_ERR_PARSE;
  }
  if (mode != NULL && *mode == 2) {
    memset(out_buf, 'X', 70u);
    out_buf[70] = '\0';
    return CMN_SUCCESS;
  }
  return cmn_sprintf_s(out_buf, buf_cap, "C" CMN_INT32_FMT "=" CMN_INT32_FMT,
                       (int)col_index,
                       (int)(col_index == 0u ? fe->id : fe->count));
}

/**
 * @brief Custom row formatter callback used in list box binding tests.
 * @param meta Entity table metadata.
 * @param entity Hydrated `flat_entity_s` pointer.
 * @param userdata Mode flag (`int *`: `0` = normal, `1` = error, `2` =
 * overflow).
 * @param out_buf Destination row buffer.
 * @param buf_cap Capacity of `out_buf`.
 * @return CMN_SUCCESS or injected test failure.
 */
static cmn_error_e custom_row_formatter(const c_orm_table_meta_t *meta,
                                        const void *entity, void *userdata,
                                        char *out_buf, size_t buf_cap) {
  const struct flat_entity_s *fe = (const struct flat_entity_s *)entity;
  const int *mode = (const int *)userdata;

  if (meta == NULL) {
    return CMN_ERR_INVAL;
  }
  if (mode != NULL && *mode == 1) {
    return CMN_ERR_PARSE;
  }
  if (mode != NULL && *mode == 2) {
    memset(out_buf, 'Y', 140u);
    out_buf[140] = '\0';
    return CMN_SUCCESS;
  }
  return cmn_sprintf_s(out_buf, buf_cap, "Row#" CMN_INT32_FMT ":" CMN_INT32_FMT,
                       (int)fe->id, (int)fe->count);
}

/**
 * @brief Populates 2-column metadata for `struct test_entity_s` (`id`, `name`).
 * @param meta Table metadata struct to initialize.
 * @param cols Array of at least 2 column descriptors.
 * @return `CMN_SUCCESS` on success, or `CMN_ERR_INVAL` if inputs are NULL.
 */
static cmn_error_e init_basic_test_meta(c_orm_table_meta_t *meta,
                                        c_orm_column_meta_t *cols) {
  if (meta == NULL || cols == NULL) {
    return CMN_ERR_INVAL;
  }
  memset(meta, 0, sizeof(*meta));
  memset(cols, 0, 2u * sizeof(c_orm_column_meta_t));

  cols[0].name = "id";
  cols[0].type = C_ORM_TYPE_INT32;
  cols[0].offset = offsetof(struct test_entity_s, id);
  cols[0].is_pk = 1;

  cols[1].name = "name";
  cols[1].type = C_ORM_TYPE_STRING;
  cols[1].offset = offsetof(struct test_entity_s, name);
  cols[1].is_nullable = 1;

  meta->name = "test_table";
  meta->columns = cols;
  meta->num_columns = 2u;
  meta->struct_size = sizeof(struct test_entity_s);
  meta->query_insert = "INSERT INTO test_table (id, name) VALUES (?, ?)";
  meta->query_update = "UPDATE test_table SET id = ?, name = ? WHERE id = ?";
  meta->query_delete_by_pk = "DELETE FROM test_table WHERE id = ?";
  meta->query_select_by_pk = "SELECT id, name FROM test_table WHERE id = ?";
  meta->query_select_all = "SELECT id, name FROM test_table ORDER BY id ASC";
  return CMN_SUCCESS;
}

/**
 * @brief Tests Room database lifecycle, transactions, invalidation signals,
 * DAO CRUD, `cdd-c` struct<->JSON codecs, and HTTP synchronization.
 * @return Greatest test result code.
 */
TEST test_room_basic_crud_and_sync(void) {
  cmn_room_db_t *db = NULL;
  cmn_room_db_t *cfg_db = NULL;
  cfc_room_config_t cfg;
  cfc_room_db_t *cfc_db = NULL;
  cmn_room_dao_t *dao = NULL;
  cfc_room_dao_t *cfc_dao = NULL;
  cmn_room_sync_t *sync = NULL;
  cfc_room_sync_t *cfc_sync = NULL;
  cfc_room_sync_config_t sync_cfg;
  cfc_signal_t *ver_sig = NULL;
  cfc_signal_payload_u ver_val;
  c_orm_table_meta_t meta;
  c_orm_column_meta_t cols[2];
  struct test_entity_s in_entity;
  struct test_entity_s out_entity;
  struct test_entity_s json_entity;
  cfc_room_array_t all_rows;
  char john_doe_buf[] = "John Doe";
  char jane_up_buf[] = "John Updated";
  char *json_str = NULL;
  struct HttpClient http_client;
  int sync_calls = 0;
  size_t row_count = 0u;
  size_t pending_count = 99u;

  ASSERT_EQ(CMN_SUCCESS, init_basic_test_meta(&meta, cols));
  memset(&in_entity, 0, sizeof(in_entity));
  memset(&out_entity, 0, sizeof(out_entity));
  memset(&json_entity, 0, sizeof(json_entity));
  memset(&all_rows, 0, sizeof(all_rows));
  memset(&http_client, 0, sizeof(http_client));
  memset(&cfg, 0, sizeof(cfg));
  memset(&sync_cfg, 0, sizeof(sync_cfg));

  cfg.db_path = ":memory:";
  cfg.schema_version = 1u;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_open(&cfg, &cfg_db));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_get_cfc(cfg_db, &cfc_db));
  ASSERT(cfc_db != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&cfg_db));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_create(":memory:", &db));
  ASSERT_EQ(
      CMN_SUCCESS,
      cmn_room_db_execute(
          db, "CREATE TABLE test_table (id INTEGER PRIMARY KEY, name TEXT)"));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &meta, &dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_get_cfc(dao, &cfc_dao));
  ASSERT(cfc_dao != NULL);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_invalidation_get_table_signal(db, "test_table", &ver_sig));
  ASSERT(ver_sig != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_invalidation_notify_table(db, "test_table"));
  ASSERT_EQ(CFC_OK, cfc_signal_peek(ver_sig, &ver_val));
  ASSERT_EQ(1, (int)ver_val.i64_val);

  /* Transaction commit & rollback */
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_begin_transaction(db));
  in_entity.id = 10;
  in_entity.name = john_doe_buf;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(dao, &in_entity));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_rollback_transaction(db));
  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_room_dao_find_by_id_int32(dao, 10, &out_entity));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_begin_transaction(db));
  in_entity.id = 42;
  in_entity.name = john_doe_buf;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(dao, &in_entity));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_commit_transaction(db));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_find_by_id_int32(dao, 42, &out_entity));
  ASSERT_EQ(42, out_entity.id);
  ASSERT_STR_EQ("John Doe", out_entity.name);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_entity_free_fields(&meta, &out_entity));

  /* Update, upsert, count, find_all, delete */
  in_entity.id = 42;
  in_entity.name = jane_up_buf;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_update(dao, &in_entity));
  in_entity.id = 43;
  in_entity.name = john_doe_buf;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_upsert(dao, &in_entity));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_count(dao, &row_count));
  ASSERT_EQ(2u, row_count);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_find_all(dao, &all_rows));
  ASSERT_EQ(2u, all_rows.length);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_array_free(&meta, &all_rows));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_delete_by_id_int32(dao, 43));
  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_room_dao_find_by_id_int32(dao, 999, &out_entity));

  /* cdd-c struct <-> JSON serialization */
  in_entity.id = 88;
  in_entity.name = john_doe_buf;
  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_json_entity_to_string(&meta, NULL, &in_entity, &json_str));
  ASSERT(json_str != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_json_entity_from_string(&meta, NULL, json_str,
                                                          &json_entity));
  ASSERT_EQ(88, json_entity.id);
  ASSERT_STR_EQ("John Doe", json_entity.name);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_entity_free_fields(&meta, &json_entity));
  ASSERT_EQ(CMN_SUCCESS, cmn_free((void **)&json_str));

  /* 1-call cmn_room_dao_sync */
  ASSERT_EQ(C_ABSTRACT_HTTP_SUCCESS, http_client_init(&http_client));
  http_client.transport = (struct HttpTransportContext *)(void *)&sync_calls;
  http_client.send = mock_http_send_ok;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_sync(dao, &http_client,
                                           "https://api.example.com/tasks"));
  ASSERT_EQ(1, sync_calls);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_find_by_id_int32(dao, 77, &out_entity));
  ASSERT_STR_EQ("Remote Jane", out_entity.name);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_entity_free_fields(&meta, &out_entity));

  http_client.send = mock_http_send_500;
  ASSERT_EQ(
      CMN_ERR_HTTP_STATUS,
      cmn_room_dao_sync(dao, &http_client, "https://api.example.com/tasks"));

  http_client.send = mock_http_send_err;
  http_client.transport = NULL;
  ASSERT_EQ(
      CMN_ERR_NETWORK,
      cmn_room_dao_sync(dao, &http_client, "https://api.example.com/tasks"));

  /* Persistent offline-first cmn_room_sync_t push / pull / run */
  http_client.send = mock_http_send_ok;
  http_client.transport = (struct HttpTransportContext *)(void *)&sync_calls;
  sync_cfg.http_client = &http_client;
  sync_cfg.collection_url = "https://api.example.com/tasks";
  sync_cfg.conflict_policy = CFC_CONFLICT_SERVER_WINS;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_create(dao, &sync_cfg, &sync));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_get_cfc(sync, &cfc_sync));
  ASSERT(cfc_sync != NULL);

  in_entity.id = 55;
  in_entity.name = john_doe_buf;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(dao, &in_entity));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_get_pending_count(sync, &pending_count));
  ASSERT_EQ(1u, pending_count);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_push(sync));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_get_pending_count(sync, &pending_count));
  ASSERT_EQ(0u, pending_count);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_pull(sync));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_run(sync));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_destroy(&sync));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
  PASS();
}

/**
 * @brief Tests NULL and invalid argument handling across all Room APIs.
 * @return Greatest test result code.
 */
TEST test_room_nulls(void) {
  cmn_room_db_t *db = NULL;
  cfc_room_db_t *cfc_db = NULL;
  cfc_room_config_t bad_cfg;
  cmn_room_dao_t *dao = NULL;
  cmn_room_dao_t *empty_dao = NULL;
  cmn_room_dao_t *nullcols_dao = NULL;
  cfc_room_dao_t *cfc_dao = NULL;
  cmn_room_sync_t *sync = NULL;
  cfc_room_sync_t *cfc_sync = NULL;
  cfc_room_sync_config_t bad_sync_cfg;
  cmn_room_paging_t *paging = NULL;
  cfc_data_source_t *ds = NULL;
  cmn_room_widget_binding_t *binding = NULL;
  cmn_tableview_t *tv = NULL;
  cmn_listbox_t *lb = NULL;
  cfc_signal_t *sig = NULL;
  c_orm_table_meta_t meta;
  c_orm_table_meta_t bad_meta;
  c_orm_table_meta_t empty_meta;
  c_orm_table_meta_t nullcols_meta;
  c_orm_column_meta_t cols[2];
  struct HttpClient dummy_http;
  c_orm_db_t bad_orm;
  size_t cnt = 0u;

  ASSERT_EQ(CMN_SUCCESS, init_basic_test_meta(&meta, cols));
  memset(&bad_meta, 0, sizeof(bad_meta));
  memset(&empty_meta, 0, sizeof(empty_meta));
  memset(&nullcols_meta, 0, sizeof(nullcols_meta));
  memset(&bad_cfg, 0, sizeof(bad_cfg));
  memset(&bad_sync_cfg, 0, sizeof(bad_sync_cfg));
  memset(&dummy_http, 0, sizeof(dummy_http));
  memset(&bad_orm, 0, sizeof(bad_orm));

  empty_meta.name = "empty_cols";
  empty_meta.struct_size = sizeof(int32_t);
  empty_meta.num_columns = 0u;

  nullcols_meta.name = "null_cols";
  nullcols_meta.struct_size = sizeof(int32_t);
  nullcols_meta.num_columns = 1u;
  nullcols_meta.columns = NULL;

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_create(NULL, &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_create(":memory:", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_create("", &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_open(NULL, &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_open(&bad_cfg, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_open(&bad_cfg, &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_wrap_orm(NULL, NULL, &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_wrap_orm(&bad_orm, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_wrap_orm(&bad_orm, NULL, &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_destroy(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_destroy(&db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_get_cfc(NULL, &cfc_db));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_create(":memory:", &db));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_get_cfc(db, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_execute(NULL, "SELECT 1"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_execute(db, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_begin_transaction(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_commit_transaction(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_db_rollback_transaction(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_invalidation_notify_table(NULL, "t"));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_invalidation_get_table_signal(NULL, "t", &sig));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_create(NULL, &meta, &dao));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_create(db, NULL, &dao));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_create(db, &meta, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_create(db, &bad_meta, &dao));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_destroy(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_destroy(&dao));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_get_cfc(NULL, &cfc_dao));

  ASSERT_EQ(
      CMN_SUCCESS,
      cmn_room_db_execute(
          db, "CREATE TABLE test_table (id INTEGER PRIMARY KEY, name TEXT)"));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &meta, &dao));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_get_cfc(dao, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_insert(NULL, (void *)0x1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_insert(dao, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_upsert(NULL, (void *)0x1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_update(NULL, (void *)0x1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_delete_by_id_int32(NULL, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_find_by_id_int32(NULL, 1, (void *)0x1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_find_by_id_int32(dao, 1, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_find_all(NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_count(NULL, &cnt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_observe_all(NULL, NULL, &sig));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_observe_all(dao, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_unobserve(NULL, sig));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_unobserve(dao, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_sync(NULL, &dummy_http, "http"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_sync(dao, NULL, "http"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_sync(dao, &dummy_http, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_sync(dao, &dummy_http, ""));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_create(NULL, &bad_sync_cfg, &sync));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_create(dao, NULL, &sync));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_create(dao, &bad_sync_cfg, NULL));
  bad_sync_cfg.http_client = &dummy_http;
  bad_sync_cfg.collection_url = "";
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_create(dao, &bad_sync_cfg, &sync));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_destroy(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_destroy(&sync));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_get_cfc(NULL, &cfc_sync));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_run(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_push(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_pull(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_get_pending_count(NULL, &cnt));

  bad_sync_cfg.http_client = NULL;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_create(dao, &bad_sync_cfg, &sync));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_sync_get_cfc(sync, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_destroy(&sync));

  /* Paging & widget binding NULL / invalid metadata checks */
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &empty_meta, &empty_dao));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_dao_create(db, &nullcols_meta, &nullcols_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_create(NULL, 10u, &ds, &paging));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_create(dao, 10u, NULL, &paging));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_create(dao, 10u, &ds, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_create(dao, 0u, &ds, &paging));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_create(empty_dao, 10u, &ds, &paging));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_create(nullcols_dao, 10u, &ds, &paging));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_destroy(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_destroy(&paging));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_paging_reload(NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_tableview(NULL, NULL, tv, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_tableview(dao, NULL, NULL, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_tableview(dao, NULL, tv, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_bind_tableview(empty_dao, NULL, tv,
                                                       NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_tableview(dao, NULL, (cmn_tableview_t *)lb, NULL,
                                        NULL, &binding));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_listbox(NULL, NULL, lb, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_listbox(dao, NULL, NULL, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_listbox(dao, NULL, lb, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_bind_listbox(empty_dao, NULL, lb, NULL,
                                                     NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_dao_bind_listbox(dao, NULL, (cmn_listbox_t *)tv, NULL,
                                      NULL, &binding));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_create(dao, 10u, &ds, &paging));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_tableview(NULL, tv, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_tableview(paging, NULL, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_tableview(paging, tv, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_tableview(paging, (cmn_tableview_t *)lb, NULL,
                                           NULL, &binding));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_listbox(NULL, lb, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_listbox(paging, NULL, NULL, NULL, &binding));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_room_paging_bind_listbox(paging, lb, NULL, NULL, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_widget_binding_destroy(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_widget_binding_destroy(&binding));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_destroy(&paging));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_destroy(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&nullcols_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&empty_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
  PASS();
}

/**
 * @brief Tests native `cmn_tableview_t` and `cmn_listbox_t` reactive bindings
 * across `cfc_room_dao_observe_all` and `cfc_room_paging_t`, including all
 * default and custom formatters and error branches.
 * @return Greatest test result code.
 */
TEST test_room_widget_bindings_and_paging(void) {
  cmn_room_db_t *db = NULL;
  cmn_room_dao_t *rich_dao = NULL;
  cmn_room_dao_t *flat_dao = NULL;
  cmn_room_dao_t *wide_dao = NULL;
  cmn_room_paging_t *paging = NULL;
  cmn_room_paging_t *flat_paging = NULL;
  cfc_data_source_t *ds = NULL;
  cfc_data_source_t *flat_ds = NULL;
  cmn_room_widget_binding_t *tv_bind = NULL;
  cmn_room_widget_binding_t *lb_bind = NULL;
  cmn_room_widget_binding_t *dao_tv_bind = NULL;
  cmn_room_widget_binding_t *dao_lb_bind = NULL;
  cmn_tableview_t *tv = NULL;
  cmn_tableview_t *tv_narrow = NULL;
  cmn_tableview_t *tv_full = NULL;
  cmn_listbox_t *lb = NULL;
  cmn_listbox_t *lb_flat = NULL;
  c_orm_table_meta_t rich_meta;
  c_orm_column_meta_t rich_cols[4];
  c_orm_table_meta_t flat_meta;
  c_orm_column_meta_t flat_cols[2];
  c_orm_table_meta_t wide_meta;
  c_orm_column_meta_t wide_cols[9];
  struct test_entity_s r1;
  struct test_entity_s r2;
  struct flat_entity_s f1;
  char alice_buf[] = "Alice";
  const char *cell_str = NULL;
  uint32_t rows = 0u;
  uint32_t lcount = 0u;
  int fmt_mode = 0;
  size_t k;
  cfc_room_array_t null_data_arr;

  memset(&rich_meta, 0, sizeof(rich_meta));
  memset(rich_cols, 0, sizeof(rich_cols));
  rich_cols[0].name = "id";
  rich_cols[0].type = C_ORM_TYPE_INT32;
  rich_cols[0].offset = offsetof(struct test_entity_s, id);
  rich_cols[0].is_pk = 1;
  rich_cols[1].name = "name";
  rich_cols[1].type = C_ORM_TYPE_STRING;
  rich_cols[1].offset = offsetof(struct test_entity_s, name);
  rich_cols[1].is_nullable = 1;
  rich_cols[2].name = "active";
  rich_cols[2].type = C_ORM_TYPE_BOOL;
  rich_cols[2].offset = offsetof(struct test_entity_s, active);
  rich_cols[3].name = NULL;
  rich_cols[3].type = C_ORM_TYPE_DOUBLE;
  rich_cols[3].offset = offsetof(struct test_entity_s, score);

  rich_meta.name = "rich_items";
  rich_meta.columns = rich_cols;
  rich_meta.num_columns = 4u;
  rich_meta.struct_size = sizeof(struct test_entity_s);
  rich_meta.query_insert =
      "INSERT INTO rich_items (id, name, active, score) VALUES (?, ?, ?, ?)";
  rich_meta.query_select_all =
      "SELECT id, name, active, score FROM rich_items ORDER BY id ASC";

  memset(&flat_meta, 0, sizeof(flat_meta));
  memset(flat_cols, 0, sizeof(flat_cols));
  flat_cols[0].name = "id";
  flat_cols[0].type = C_ORM_TYPE_INT32;
  flat_cols[0].offset = offsetof(struct flat_entity_s, id);
  flat_cols[0].is_pk = 1;
  flat_cols[1].name = "count";
  flat_cols[1].type = C_ORM_TYPE_INT32;
  flat_cols[1].offset = offsetof(struct flat_entity_s, count);

  flat_meta.name = "flat_items";
  flat_meta.columns = flat_cols;
  flat_meta.num_columns = 2u;
  flat_meta.struct_size = sizeof(struct flat_entity_s);
  flat_meta.query_insert = "INSERT INTO flat_items (id, count) VALUES (?, ?)";
  flat_meta.query_select_all =
      "SELECT id, count FROM flat_items ORDER BY id ASC";

  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_create(":memory:", &db));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_db_execute(
                db, "CREATE TABLE rich_items (id INTEGER PRIMARY KEY, "
                    "name TEXT, active INTEGER, score REAL)"));
  ASSERT_EQ(
      CMN_SUCCESS,
      cmn_room_db_execute(
          db,
          "CREATE TABLE flat_items (id INTEGER PRIMARY KEY, count INTEGER)"));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &rich_meta, &rich_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &flat_meta, &flat_dao));

  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_create(rich_dao, 2u, &ds, &paging));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_paging_bind_tableview(paging, tv, NULL, NULL, &tv_bind));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_paging_bind_listbox(paging, lb, NULL, NULL, &lb_bind));

  /* Insert two rows (active=1 non-NULL string, and active=0 NULL string) */
  memset(&r1, 0, sizeof(r1));
  r1.id = 1;
  r1.name = alice_buf;
  r1.active = 1u;
  r1.score = 9.5;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(rich_dao, &r1));

  memset(&r2, 0, sizeof(r2));
  r2.id = 2;
  r2.name = NULL;
  r2.active = 0u;
  r2.score = 4.0;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(rich_dao, &r2));

  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_row_count(tv, &rows));
  ASSERT_EQ(2u, rows);
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 0u, 0u, &cell_str));
  ASSERT_STR_EQ("1", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 0u, 1u, &cell_str));
  ASSERT_STR_EQ("Alice", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 0u, 2u, &cell_str));
  ASSERT_STR_EQ("true", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 0u, 3u, &cell_str));
  ASSERT_STR_EQ("", cell_str);

  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 1u, 1u, &cell_str));
  ASSERT_STR_EQ("", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 1u, 2u, &cell_str));
  ASSERT_STR_EQ("false", cell_str);

  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_count(lb, &lcount));
  ASSERT_EQ(2u, lcount);
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_item_text(lb, 0u, &cell_str));
  ASSERT_STR_EQ("Alice", cell_str);

  /* Explicit reload and NULL/empty page notifications */
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_reload(paging));
  ASSERT_EQ(CFC_OK, cfc_data_source_notify_loaded(ds, NULL, 0u, 0u));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_row_count(tv, &rows));
  ASSERT_EQ(0u, rows);

  memset(&null_data_arr, 0, sizeof(null_data_arr));
  ASSERT_EQ(CFC_OK, cfc_data_source_notify_loaded(ds, &null_data_arr, 0u, 0u));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&tv_bind));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&lb_bind));

  /* Pre-configured narrower column count (tv_cols < meta->num_columns) */
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv_narrow));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_add_column(tv_narrow, "OnlyID", 80));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_reload(paging));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_bind_tableview(paging, tv_narrow, NULL,
                                                        NULL, &tv_bind));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_row_count(tv_narrow, &rows));
  ASSERT_EQ(2u, rows);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&tv_bind));

  /* DAO-direct observe_all bindings on flat_dao (default + custom formatters)
   */
  f1.id = 7;
  f1.count = 99;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(flat_dao, &f1));

  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb_flat));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_bind_listbox(flat_dao, NULL, lb_flat,
                                                   NULL, NULL, &dao_lb_bind));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_item_text(lb_flat, 0u, &cell_str));
  ASSERT_STR_EQ("7", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&dao_lb_bind));

  fmt_mode = 0;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_bind_tableview(flat_dao, NULL, tv_narrow,
                                                     custom_cell_formatter,
                                                     &fmt_mode, &dao_tv_bind));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_tableview_get_cell_text(tv_narrow, 0u, 0u, &cell_str));
  ASSERT_STR_EQ("C0=7", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&dao_tv_bind));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_bind_listbox(flat_dao, NULL, lb_flat,
                                                   custom_row_formatter,
                                                   &fmt_mode, &dao_lb_bind));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_item_text(lb_flat, 0u, &cell_str));
  ASSERT_STR_EQ("Row#7:99", cell_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&dao_lb_bind));

  /* Formatter failure & cell/item overflow failure branches */
  fmt_mode = 1;
  ASSERT_EQ(CMN_ERR_PARSE, cmn_room_dao_bind_tableview(
                               flat_dao, NULL, tv_narrow, custom_cell_formatter,
                               &fmt_mode, &dao_tv_bind));
  ASSERT_EQ(CMN_ERR_PARSE, cmn_room_dao_bind_listbox(flat_dao, NULL, lb_flat,
                                                     custom_row_formatter,
                                                     &fmt_mode, &dao_lb_bind));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_room_paging_create(flat_dao, 10u, &flat_ds, &flat_paging));
  ASSERT_EQ(CMN_ERR_PARSE, cmn_room_paging_bind_tableview(
                               flat_paging, tv_narrow, custom_cell_formatter,
                               &fmt_mode, &tv_bind));

  fmt_mode = 2;
  ASSERT_NEQ(CMN_SUCCESS, cmn_room_dao_bind_tableview(flat_dao, NULL, tv_narrow,
                                                      custom_cell_formatter,
                                                      &fmt_mode, &dao_tv_bind));
  ASSERT_NEQ(CMN_SUCCESS, cmn_room_dao_bind_listbox(flat_dao, NULL, lb_flat,
                                                    custom_row_formatter,
                                                    &fmt_mode, &dao_lb_bind));

  /* Destroyed widget error during live refresh */
  fmt_mode = 0;
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_bind_tableview(flat_dao, NULL, tv_narrow,
                                                     NULL, NULL, &dao_tv_bind));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tv_narrow));
  f1.id = 8;
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_insert(flat_dao, &f1));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&dao_tv_bind));

  /* Exceeding CMN_TABLEVIEW_MAX_COLS (8) in auto-column add & MAX_ROWS (32) */
  memset(&wide_meta, 0, sizeof(wide_meta));
  memset(wide_cols, 0, sizeof(wide_cols));
  for (k = 0u; k < 9u; ++k) {
    wide_cols[k].name = "c";
    wide_cols[k].type = C_ORM_TYPE_INT32;
    wide_cols[k].offset = 0u;
    wide_cols[k].is_pk = (k == 0u) ? 1 : 0;
  }
  wide_meta.name = "flat_items";
  wide_meta.columns = wide_cols;
  wide_meta.num_columns = 9u;
  wide_meta.struct_size = sizeof(struct flat_entity_s);
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &wide_meta, &wide_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv_full));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_room_dao_bind_tableview(wide_dao, NULL, tv_full, NULL, NULL,
                                        &dao_tv_bind));

  for (k = 10u; k < 45u; ++k) {
    f1.id = (int32_t)k;
    f1.count = (int32_t)k;
    ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_insert(flat_dao, &f1));
  }
  ASSERT_EQ(CMN_ERR_INVAL, cmn_room_dao_bind_tableview(flat_dao, NULL, tv, NULL,
                                                       NULL, &dao_tv_bind));

  /* Direct observe_all / unobserve */
  {
    cfc_signal_t *obs = NULL;
    ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_observe_all(flat_dao, NULL, &obs));
    ASSERT(obs != NULL);
    ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_unobserve(flat_dao, obs));
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tv_full));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_destroy(&lb_flat));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_destroy(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_destroy(&flat_paging));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_destroy(&paging));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&wide_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&flat_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&rich_dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
  PASS();
}

/**
 * @brief Tests OOM rollback across `cmn_room_db_*`, `cmn_room_dao_*`,
 * `cmn_room_sync_*`, `cmn_room_paging_*`, and widget bindings.
 * @return Greatest test result code.
 */
TEST test_room_oom(void) {
  cmn_room_db_t *db = NULL;
  cfc_room_config_t cfg;
  c_orm_table_meta_t meta;
  c_orm_column_meta_t cols[2];
  cfc_room_sync_config_t sync_cfg;
  cmn_room_dao_t *dao = NULL;
  cmn_room_sync_t *sync = NULL;
  cmn_room_paging_t *paging = NULL;
  cfc_data_source_t *ds = NULL;
  cmn_room_widget_binding_t *binding = NULL;
  cmn_tableview_t *tv = NULL;
  cmn_listbox_t *lb = NULL;
  int i;

  memset(&cfg, 0, sizeof(cfg));
  cfg.db_path = ":memory:";
  memset(&sync_cfg, 0, sizeof(sync_cfg));

  memset(&meta, 0, sizeof(meta));
  memset(cols, 0, sizeof(cols));
  cols[0].name = "id";
  cols[0].type = C_ORM_TYPE_INT32;
  cols[0].offset = offsetof(struct flat_entity_s, id);
  cols[0].is_pk = 1;
  cols[1].name = "count";
  cols[1].type = C_ORM_TYPE_INT32;
  cols[1].offset = offsetof(struct flat_entity_s, count);
  meta.name = "flat_oom";
  meta.columns = cols;
  meta.num_columns = 2u;
  meta.struct_size = sizeof(struct flat_entity_s);
  meta.query_select_all = "SELECT id, count FROM flat_oom";

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_db_create(":memory:", &db);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_db_open(&cfg, &db);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_create(":memory:", &db));
  ASSERT_EQ(
      CMN_SUCCESS,
      cmn_room_db_execute(
          db, "CREATE TABLE flat_oom (id INTEGER PRIMARY KEY, count INTEGER)"));

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_dao_create(db, &meta, &dao);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }
  ASSERT(dao != NULL);

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_sync_create(dao, &sync_cfg, &sync);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_room_sync_destroy(&sync));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_paging_create(dao, 5u, &ds, &paging);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }
  ASSERT(paging != NULL);

  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb));

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_dao_bind_tableview(dao, NULL, tv, NULL, NULL, &binding);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&binding));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_dao_bind_listbox(dao, NULL, lb, NULL, NULL, &binding);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&binding));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_paging_bind_listbox(paging, lb, NULL, NULL, &binding);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_room_widget_binding_destroy(&binding));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_destroy(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_paging_destroy(&paging));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
  PASS();
}

/**
 * @brief Tests SQLite syntax, missing table, and invalid path DB errors.
 * @return Greatest test result code.
 */
TEST test_room_db_and_dao_errors(void) {
  cmn_room_db_t *db = NULL;
  cmn_room_dao_t *dao = NULL;
  c_orm_table_meta_t meta;
  c_orm_column_meta_t cols[1];
  struct test_entity_s in_entity;
  struct test_entity_s out_entity;

  ASSERT_EQ(CMN_ERR_DB,
            cmn_room_db_create("/root/invalid/path/db.sqlite", &db));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_create(":memory:", &db));
  ASSERT_EQ(CMN_ERR_DB, cmn_room_db_execute(db, "INVALID SQL JIBBERISH"));

  memset(&meta, 0, sizeof(meta));
  memset(cols, 0, sizeof(cols));
  memset(&in_entity, 0, sizeof(in_entity));
  cols[0].name = "id";
  cols[0].type = C_ORM_TYPE_INT32;
  cols[0].offset = offsetof(struct test_entity_s, id);
  cols[0].is_pk = 1;
  meta.name = "non_existent_table";
  meta.columns = cols;
  meta.num_columns = 1u;
  meta.struct_size = sizeof(struct test_entity_s);
  meta.query_insert = "INSERT INTO non_existent_table (id) VALUES (?)";
  meta.query_select_by_pk = "SELECT id FROM non_existent_table WHERE id = ?";

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_create(db, &meta, &dao));
  ASSERT_EQ(CMN_ERR_DB, cmn_room_dao_insert(dao, &in_entity));
  ASSERT_EQ(CMN_ERR_DB, cmn_room_dao_find_by_id_int32(dao, 1, &out_entity));

  ASSERT_EQ(CMN_SUCCESS, cmn_room_dao_destroy(&dao));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
  PASS();
}

/**
 * @brief Mock c-orm step function that returns `C_ORM_ERROR_STEP`.
 * @param query Unused query handle.
 * @param out_has_row Unused row indicator.
 * @return `C_ORM_ERROR_STEP`.
 */
static c_orm_error_t mock_step_fail(c_orm_query_t *query, int *out_has_row) {
  if (out_has_row != NULL) {
    *out_has_row = (query == NULL) ? -1 : 0;
  }
  return C_ORM_ERROR_STEP;
}

/**
 * @brief Mock c-orm prepare function that succeeds.
 * @param db Unused database handle.
 * @param sql Unused SQL string.
 * @param out_query Output query pointer.
 * @return `C_ORM_OK`.
 */
static c_orm_error_t mock_prepare_ok(c_orm_db_t *db, const char *sql,
                                     c_orm_query_t **out_query) {
  if (db == NULL || sql == NULL || out_query == NULL) {
    return C_ORM_ERROR_MEMORY;
  }
  *out_query = (c_orm_query_t *)0x1234;
  return C_ORM_OK;
}

/**
 * @brief Mock c-orm finalize function that succeeds.
 * @param query Unused query handle.
 * @return `C_ORM_OK`.
 */
static c_orm_error_t mock_finalize_ok(c_orm_query_t *query) {
  return (query != NULL) ? C_ORM_OK : C_ORM_ERROR_MEMORY;
}

/**
 * @brief Mock c-orm disconnect function that succeeds.
 * @param db Database handle.
 * @return `C_ORM_OK`.
 */
static c_orm_error_t mock_disconnect_ok(c_orm_db_t *db) {
  return (db != NULL) ? C_ORM_OK : C_ORM_ERROR_CONNECTION;
}

/**
 * @brief Tests `cmn_room_db_wrap_orm` with a custom mock `c_orm_db_t` driver
 * vtable and OOM rollback.
 * @return Greatest test result code.
 */
TEST test_room_mocked_orm_driver(void) {
  cmn_room_db_t *db = NULL;
  c_orm_db_t fake_orm_db;
  c_orm_driver_vtable_t fake_vtable;
  int i;

  memset(&fake_orm_db, 0, sizeof(fake_orm_db));
  memset(&fake_vtable, 0, sizeof(fake_vtable));

  fake_vtable.prepare = mock_prepare_ok;
  fake_vtable.step = mock_step_fail;
  fake_vtable.finalize = mock_finalize_ok;
  fake_vtable.disconnect = mock_disconnect_ok;
  fake_orm_db.vtable = &fake_vtable;

  for (i = 0; i < 8; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_room_db_wrap_orm(&fake_orm_db, NULL, &db);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }
  ASSERT(db != NULL);
  ASSERT_EQ(CMN_ERR_DB, cmn_room_db_execute(db, "SELECT 1"));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&db));
  PASS();
}

/**
 * @brief Test suite for Room ORM, invalidation, sync, and paging.
 */
SUITE(room_suite) {
  RUN_TEST(test_room_basic_crud_and_sync);
  RUN_TEST(test_room_nulls);
  RUN_TEST(test_room_widget_bindings_and_paging);
  RUN_TEST(test_room_oom);
  RUN_TEST(test_room_db_and_dao_errors);
  RUN_TEST(test_room_mocked_orm_driver);
}
