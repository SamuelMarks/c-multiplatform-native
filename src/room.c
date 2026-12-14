/* clang-format off */
#include <string.h>
#include "cmn/room.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cfc/signals.h"
#include "cmn_internal.h"
/* clang-format on */

/**
 * @file room.c
 * @brief Implementation of Room database, invalidation, reactive DAO queries,
 * cdd-c JSON offline synchronization, and native widget paging bindings over
 * c-frontend-core.
 */

/**
 * @brief Internal representation of a Room database connection.
 */
struct cmn_room_db_s {
  cfc_room_db_t *cfc_db; /**< Underlying c-frontend-core Room DB handle. */
};

/**
 * @brief Internal representation of a Room Data Access Object (DAO).
 */
struct cmn_room_dao_s {
  cfc_room_dao_t *cfc_dao;        /**< Underlying c-frontend-core DAO handle. */
  const c_orm_table_meta_t *meta; /**< Entity table metadata descriptor. */
};

/**
 * @brief Internal representation of a Room offline-first sync engine.
 */
struct cmn_room_sync_s {
  cfc_room_sync_t *cfc_sync; /**< Underlying c-frontend-core sync handle. */
};

/**
 * @brief Internal representation of a Room paginated DataSource bridge.
 */
struct cmn_room_paging_s {
  cfc_room_paging_t *cfc_paging;  /**< Underlying cfc paging bridge. */
  cfc_data_source_t *ds;          /**< Managed reactive DataSource handle. */
  const c_orm_table_meta_t *meta; /**< Entity table metadata descriptor. */
};

/**
 * @brief Internal representation of a reactive Room -> native widget binding.
 */
struct cmn_room_widget_binding_s {
  const c_orm_table_meta_t *meta; /**< Entity table metadata descriptor. */
  cfc_room_dao_t *owned_cfc_dao;  /**< Non-NULL when signal is DAO-observed. */
  cfc_signal_t *source_signal;    /**< Observed `cfc_room_array_t *` signal. */
  cfc_effect_t *effect;           /**< Reactive effect refreshing widget. */
  int is_tableview;  /**< Non-zero for table view, 0 for list box. */
  void *live_widget; /**< Weak bound widget pointer nulled if destroyed. */
  cmn_room_cell_format_fn cell_format_fn; /**< Optional cell formatter. */
  cmn_room_row_format_fn row_format_fn;   /**< Optional row formatter. */
  void *userdata;                         /**< User context for formatters. */
};

/* ========================================================================== */
/* Room Database Lifecycle, Transactions & Invalidation                       */
/* ========================================================================== */

/**
 * @brief Creates and initializes a Room database backed by SQLite.
 * @param db_path File path to the SQLite database (or `":memory:"`).
 * @param out_db Output pointer to the initialized Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_create(const char *db_path, cmn_room_db_t **out_db) {
  cmn_room_db_t *db = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (db_path == NULL || out_db == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_room_db_t), (void **)&db);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_room_db_open_sqlite(db_path, &db->cfc_db);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc), cmn_free((void **)&db));
  }

  *out_db = db;
  return CMN_SUCCESS;
}

/**
 * @brief Opens a SQLite-backed Room database using a full `cfc_room_config_t`
 * descriptor (schema migrations, WAL, foreign keys, UI dispatcher).
 * @param config Non-NULL Room configuration descriptor.
 * @param out_db Output pointer to the initialized Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_open(const cfc_room_config_t *config,
                             cmn_room_db_t **out_db) {
  cmn_room_db_t *db = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (config == NULL || out_db == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_room_db_t), (void **)&db);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_room_db_open(config, &db->cfc_db);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc), cmn_free((void **)&db));
  }

  *out_db = db;
  return CMN_SUCCESS;
}

/**
 * @brief Wraps an existing `c_orm_db_t` connection inside a Room database
 * handle.
 * @param existing_orm_db Connected `c_orm_db_t` handle with non-NULL vtable.
 * @param config Optional configuration descriptor (may be NULL).
 * @param out_db Output pointer receiving the wrapped Room database handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_wrap_orm(c_orm_db_t *existing_orm_db,
                                 const cfc_room_config_t *config,
                                 cmn_room_db_t **out_db) {
  cmn_room_db_t *db = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (existing_orm_db == NULL || out_db == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_room_db_t), (void **)&db);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_room_db_wrap_orm(existing_orm_db, config, &db->cfc_db);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc), cmn_free((void **)&db));
  }

  *out_db = db;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a Room database and closes its underlying connection.
 * @param db Pointer to the Room database pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_destroy(cmn_room_db_t **db) {
  cmn_room_db_t *inst;
  cfc_room_db_t *inner;

  if (db == NULL || *db == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *db;
  *db = NULL;
  inner = inst->cfc_db;
  inst->cfc_db = NULL;
  return cmn_error_combine(cmn_error_map_cfc(cfc_room_db_close(&inner)),
                           cmn_free((void **)&inst));
}

/**
 * @brief Retrieves the underlying `cfc_room_db_t *` handle.
 * @param db Non-NULL Room database handle.
 * @param out_cfc_db Non-NULL output pointer receiving borrowed `cfc_room_db_t
 * *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_room_db_get_cfc(const cmn_room_db_t *db,
                                cfc_room_db_t **out_cfc_db) {
  if (db == NULL || out_cfc_db == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cfc_db = db->cfc_db;
  return CMN_SUCCESS;
}

/**
 * @brief Executes a raw SQL query (e.g. `CREATE TABLE`) on the Room database.
 * @param db The Room database.
 * @param sql The raw SQL string to execute.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_execute(cmn_room_db_t *db, const char *sql) {
  if (db == NULL || sql == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_db_execute(db->cfc_db, sql));
}

/**
 * @brief Begins an outer SQL transaction or nested savepoint, deferring
 * reactive invalidation flushes until outermost commit.
 * @param db The Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_begin_transaction(cmn_room_db_t *db) {
  if (db == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_db_begin_transaction(db->cfc_db));
}

/**
 * @brief Commits the active savepoint or outermost transaction and flushes
 * coalesced table invalidations.
 * @param db The Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_commit_transaction(cmn_room_db_t *db) {
  if (db == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_db_commit_transaction(db->cfc_db));
}

/**
 * @brief Rolls back the active savepoint or outer transaction and discards
 * pending table invalidation bits from that scope.
 * @param db The Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_db_rollback_transaction(cmn_room_db_t *db) {
  if (db == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_db_rollback_transaction(db->cfc_db));
}

/**
 * @brief Marks `table_name` dirty in the database's `InvalidationTracker`.
 * @param db The Room database.
 * @param table_name Mutated table identifier string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_invalidation_notify_table(cmn_room_db_t *db,
                                               const char *table_name) {
  if (db == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_room_invalidation_notify_table(db->cfc_db, table_name));
}

/**
 * @brief Obtains the borrowed monotonic `INT64` reactive table version signal
 * for `table_name`.
 * @param db The Room database.
 * @param table_name Table identifier string.
 * @param out_version_signal Output receiving borrowed `cfc_signal_t *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e
cmn_room_invalidation_get_table_signal(cmn_room_db_t *db,
                                       const char *table_name,
                                       cfc_signal_t **out_version_signal) {
  if (db == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_invalidation_get_table_signal(
      db->cfc_db, table_name, out_version_signal));
}

/* ========================================================================== */
/* Room Data Access Object (DAO) & Reactive Queries                           */
/* ========================================================================== */

/**
 * @brief Creates a Data Access Object (DAO) for a specific entity metadata.
 * @param db The Room database.
 * @param meta The c-orm table metadata describing the entity.
 * @param out_dao Output pointer to the created DAO.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_create(cmn_room_db_t *db,
                                const c_orm_table_meta_t *meta,
                                cmn_room_dao_t **out_dao) {
  cmn_room_dao_t *dao = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (db == NULL || meta == NULL || out_dao == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_room_dao_t), (void **)&dao);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_room_dao_create(db->cfc_db, meta, &dao->cfc_dao);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&dao));
  }

  dao->meta = meta;
  *out_dao = dao;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a DAO and detaches any observed signals owned by it.
 * @param dao Pointer to the DAO pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_destroy(cmn_room_dao_t **dao) {
  cmn_room_dao_t *inst;
  cfc_room_dao_t *inner;

  if (dao == NULL || *dao == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *dao;
  *dao = NULL;
  inner = inst->cfc_dao;
  inst->cfc_dao = NULL;
  return cmn_error_combine(cmn_error_map_cfc(cfc_room_dao_destroy(&inner)),
                           cmn_free((void **)&inst));
}

/**
 * @brief Retrieves the underlying `cfc_room_dao_t *` handle.
 * @param dao Non-NULL DAO handle.
 * @param out_cfc_dao Non-NULL output pointer receiving borrowed `cfc_room_dao_t
 * *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_room_dao_get_cfc(const cmn_room_dao_t *dao,
                                 cfc_room_dao_t **out_cfc_dao) {
  if (dao == NULL || out_cfc_dao == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cfc_dao = dao->cfc_dao;
  return CMN_SUCCESS;
}

/**
 * @brief Inserts an entity using the DAO and notifies `InvalidationTracker`.
 * @param dao The DAO.
 * @param entity Pointer to the C struct representing the entity.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_insert(cmn_room_dao_t *dao, const void *entity) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_insert(dao->cfc_dao, entity));
}

/**
 * @brief Upserts an entity row using the DAO and notifies
 * `InvalidationTracker`.
 * @param dao The DAO.
 * @param entity Pointer to the C struct representing the entity.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_upsert(cmn_room_dao_t *dao, const void *entity) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_upsert(dao->cfc_dao, entity));
}

/**
 * @brief Updates an existing entity row by primary key and notifies
 * `InvalidationTracker`.
 * @param dao The DAO.
 * @param entity Pointer to the C struct with updated fields.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_update(cmn_room_dao_t *dao, const void *entity) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_update(dao->cfc_dao, entity));
}

/**
 * @brief Deletes an entity row by its `int32_t` primary key and notifies
 * `InvalidationTracker`.
 * @param dao The DAO.
 * @param id Primary key integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_delete_by_id_int32(cmn_room_dao_t *dao, int32_t id) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_delete_by_id_int32(dao->cfc_dao, id));
}

/**
 * @brief Finds an entity by its `int32_t` primary key.
 * @param dao The DAO.
 * @param id The primary key ID.
 * @param out_entity Pointer to the C struct to populate.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, error code
 * otherwise.
 */
cmn_error_e cmn_room_dao_find_by_id_int32(cmn_room_dao_t *dao, int32_t id,
                                          void *out_entity) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_room_dao_find_by_id_int32(dao->cfc_dao, id, out_entity));
}

/**
 * @brief Hydrates all rows from `dao`'s table into a `cfc_room_array_t`.
 * @param dao The DAO.
 * @param out_array Zero-initialized `cfc_room_array_t` output (free via
 * `cmn_room_array_free`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_find_all(cmn_room_dao_t *dao,
                                  cfc_room_array_t *out_array) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_find_all(dao->cfc_dao, out_array));
}

/**
 * @brief Counts the total number of rows currently stored in `dao`'s table.
 * @param dao The DAO.
 * @param out_count Output pointer receiving the row count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_count(cmn_room_dao_t *dao, size_t *out_count) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_count(dao->cfc_dao, out_count));
}

/**
 * @brief Releases dynamically allocated column strings/blobs/relations inside a
 * single hydrated entity struct.
 * @param meta Table metadata describing `entity`.
 * @param entity Pointer to hydrated entity struct (NULL is a safe no-op).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_entity_free_fields(const c_orm_table_meta_t *meta,
                                        void *entity) {
  return cmn_error_map_cfc(cfc_room_entity_free_fields(meta, entity));
}

/**
 * @brief Releases all element allocations and the contiguous buffer of a
 * `cfc_room_array_t`.
 * @param meta Table metadata describing array elements.
 * @param array Pointer to a `cfc_room_array_t` (NULL is a safe no-op).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_array_free(const c_orm_table_meta_t *meta,
                                cfc_room_array_t *array) {
  return cmn_error_map_cfc(cfc_room_array_free(meta, array));
}

/**
 * @brief Creates a live observed query signal (`CFC_SIGNAL_TYPE_POINTER`)
 * emitting `cfc_room_array_t *` snapshots whenever `dao`'s table commits
 * changes.
 * @param dao The DAO.
 * @param array_destructor_fn Optional payload destructor releasing old
 * `cfc_room_array_t *` snapshots (NULL uses flat-struct destructor).
 * @param out_array_signal Output receiving borrowed `cfc_signal_t *` owned by
 * `dao`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_observe_all(cmn_room_dao_t *dao,
                                     cfc_destructor_fn array_destructor_fn,
                                     cfc_signal_t **out_array_signal) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_dao_observe_all(
      dao->cfc_dao, array_destructor_fn, out_array_signal));
}

/**
 * @brief Unsubscribes and destroys a live observed query signal previously
 * created on `dao`.
 * @param dao The DAO.
 * @param observed_signal Observed signal handle returned by
 * `cmn_room_dao_observe_all`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_unobserve(cmn_room_dao_t *dao,
                                   cfc_signal_t *observed_signal) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_room_dao_unobserve(dao->cfc_dao, observed_signal));
}

/* ========================================================================== */
/* Offline-First Synchronization & cdd-c Struct <-> JSON Codecs               */
/* ========================================================================== */

/**
 * @brief Synchronizes local entities bidirectionally with a REST endpoint via
 * `cfc_room_dao_sync` (`c-orm` + `c-abstract-http` + `cdd-c` JSON codecs).
 * @param dao The DAO.
 * @param http_client The HTTP client instance from c-abstract-http.
 * @param sync_url The REST collection endpoint URL.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_sync(cmn_room_dao_t *dao,
                              struct HttpClient *http_client,
                              const char *sync_url) {
  if (dao == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_room_dao_sync(dao->cfc_dao, http_client, sync_url));
}

/**
 * @brief Creates a persistent offline-first synchronization engine attached to
 * `dao` (outbox mutation tracking, cursor/ETag delta pulls, conflict
 * resolution, OAuth2 refresh, and `cdd-c` JSON codecs).
 * @param dao Non-NULL DAO handle with at least one primary key column.
 * @param config Non-NULL synchronization configuration.
 * @param out_sync Output receiving created `cmn_room_sync_t *` handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_sync_create(cmn_room_dao_t *dao,
                                 const cfc_room_sync_config_t *config,
                                 cmn_room_sync_t **out_sync) {
  cmn_room_sync_t *sync = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (dao == NULL || config == NULL || out_sync == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_room_sync_t), (void **)&sync);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_room_sync_create(dao->cfc_dao, config, &sync->cfc_sync);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&sync));
  }

  *out_sync = sync;
  return CMN_SUCCESS;
}

/**
 * @brief Detaches and destroys a `cmn_room_sync_t` synchronization engine.
 * @param sync Pointer to the sync handle pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_sync_destroy(cmn_room_sync_t **sync) {
  cmn_room_sync_t *inst;
  cfc_room_sync_t *inner;

  if (sync == NULL || *sync == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *sync;
  *sync = NULL;
  inner = inst->cfc_sync;
  inst->cfc_sync = NULL;
  return cmn_error_combine(cmn_error_map_cfc(cfc_room_sync_destroy(&inner)),
                           cmn_free((void **)&inst));
}

/**
 * @brief Retrieves the underlying `cfc_room_sync_t *` handle.
 * @param sync Non-NULL sync handle.
 * @param out_cfc_sync Non-NULL output receiving borrowed `cfc_room_sync_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_room_sync_get_cfc(const cmn_room_sync_t *sync,
                                  cfc_room_sync_t **out_cfc_sync) {
  if (sync == NULL || out_cfc_sync == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cfc_sync = sync->cfc_sync;
  return CMN_SUCCESS;
}

/**
 * @brief Executes a full bidirectional sync cycle (`push` outbox followed by
 * `pull` delta pages).
 * @param sync Non-NULL sync engine handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_sync_run(cmn_room_sync_t *sync) {
  if (sync == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_sync_run(sync->cfc_sync));
}

/**
 * @brief Pushes all pending local outbox mutations to the remote REST endpoint.
 * @param sync Non-NULL sync engine handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_sync_push(cmn_room_sync_t *sync) {
  if (sync == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_sync_push(sync->cfc_sync));
}

/**
 * @brief Pulls remote delta pages and batch-upserts them inside a Room
 * transaction.
 * @param sync Non-NULL sync engine handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_sync_pull(cmn_room_sync_t *sync) {
  if (sync == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_sync_pull(sync->cfc_sync));
}

/**
 * @brief Queries the count of pending unpushed dirty rows in the sync outbox.
 * @param sync Non-NULL sync engine handle.
 * @param out_count Non-NULL output receiving pending dirty row count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_sync_get_pending_count(cmn_room_sync_t *sync,
                                            size_t *out_count) {
  if (sync == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(
      cfc_room_sync_get_pending_count(sync->cfc_sync, out_count));
}

/**
 * @brief Serializes a C entity struct into a compact heap-allocated JSON object
 * string via `cdd-c` (`cfc_room_json_entity_to_string`; free with `cmn_free`).
 * @param meta Table metadata describing `entity` (may be NULL when `codec`
 * supplies `to_json_fn` or `reflect_type`).
 * @param codec Optional `cdd-c` JSON codec descriptor (may be NULL).
 * @param entity Non-NULL entity struct pointer.
 * @param out_json Non-NULL output receiving heap-allocated JSON string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_json_entity_to_string(const c_orm_table_meta_t *meta,
                                           const cfc_room_json_codec_t *codec,
                                           const void *entity,
                                           char **out_json) {
  return cmn_error_map_cfc(
      cfc_room_json_entity_to_string(meta, codec, NULL, entity, out_json));
}

/**
 * @brief Hydrates an entity C struct from a JSON object string via `cdd-c`
 * (`cfc_room_json_entity_from_string`).
 * @param meta Table metadata describing `out_entity` (may be NULL when `codec`
 * supplies `from_json_fn` or `reflect_type`).
 * @param codec Optional `cdd-c` JSON codec descriptor (may be NULL).
 * @param json_str Non-NULL NUL-terminated JSON object text.
 * @param out_entity Non-NULL pointer to caller-allocated entity struct.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_json_entity_from_string(const c_orm_table_meta_t *meta,
                                             const cfc_room_json_codec_t *codec,
                                             const char *json_str,
                                             void *out_entity) {
  return cmn_error_map_cfc(
      cfc_room_json_entity_from_string(meta, codec, json_str, out_entity));
}

/* ========================================================================== */
/* Room Paging DataSource & Native Widget Reactive Bindings                   */
/* ========================================================================== */

/**
 * @brief Validates that entity table metadata defines at least one column for
 * paging and widget rendering.
 * @param meta Entity table metadata descriptor.
 * @return CMN_SUCCESS if valid, CMN_ERR_INVAL otherwise.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_room_validate_bind_meta(const c_orm_table_meta_t *meta) {
  if (meta->num_columns == 0u || meta->columns == NULL) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Creates a Room DAO paging bridge and its managed `cfc_data_source_t`,
 * loading the initial page `[0, page_size)` and subscribing to
 * `InvalidationTracker`.
 * @param dao Non-NULL DAO handle.
 * @param page_size Default page size (`>= 1`).
 * @param out_ds Non-NULL output receiving borrowed `cfc_data_source_t *`.
 * @param out_paging Non-NULL output receiving created `cmn_room_paging_t *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_paging_create(cmn_room_dao_t *dao, uint32_t page_size,
                                   cfc_data_source_t **out_ds,
                                   cmn_room_paging_t **out_paging) {
  cmn_room_paging_t *paging = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (dao == NULL || out_ds == NULL || out_paging == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_room_validate_bind_meta(dao->meta);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_calloc(1u, sizeof(cmn_room_paging_t), (void **)&paging);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_room_paging_create(dao->cfc_dao, page_size, &paging->ds,
                                  &paging->cfc_paging);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&paging));
  }

  paging->meta = dao->meta;
  *out_ds = paging->ds;
  *out_paging = paging;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a `cmn_room_paging_t` bridge and its managed
 * `cfc_data_source_t`.
 * @param paging Pointer to the paging handle pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_paging_destroy(cmn_room_paging_t **paging) {
  cmn_room_paging_t *inst;
  cfc_room_paging_t *inner;

  if (paging == NULL || *paging == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *paging;
  *paging = NULL;
  inner = inst->cfc_paging;
  inst->cfc_paging = NULL;
  return cmn_error_combine(cmn_error_map_cfc(cfc_room_paging_destroy(&inner)),
                           cmn_free((void **)&inst));
}

/**
 * @brief Re-executes the active paginated query on `paging`.
 * @param paging Non-NULL Room paging handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_paging_reload(cmn_room_paging_t *paging) {
  if (paging == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_room_paging_reload(paging->cfc_paging));
}

/**
 * @brief Default metadata-driven cell formatter converting an entity column
 * (`INT32`, `STRING`, `BOOL`, or fallback `""`) into UTF-8 text.
 * @param meta Non-NULL entity table metadata with `num_columns >= 1`.
 * @param entity Non-NULL entity struct pointer.
 * @param col_index Column index in `[0, meta->num_columns)`.
 * @param out_buf Destination UTF-8 buffer.
 * @param buf_cap Destination buffer byte capacity.
 * @return CMN_SUCCESS on success, or formatting error code.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_room_default_format_cell(const c_orm_table_meta_t *meta, const void *entity,
                             size_t col_index, char *out_buf, size_t buf_cap) {
  const c_orm_column_meta_t *col = &meta->columns[col_index];
  const unsigned char *base = (const unsigned char *)entity + col->offset;

  if (col->type == C_ORM_TYPE_INT32) {
    int32_t v_i32 = 0;
    memcpy(&v_i32, base, sizeof(int32_t));
    return cmn_sprintf_s(out_buf, buf_cap, CMN_INT32_FMT, (int)v_i32);
  }
  if (col->type == C_ORM_TYPE_STRING) {
    const char *const *str_slot = (const char *const *)(const void *)base;
    const char *v_str = *str_slot;
    return cmn_strcpy_s(out_buf, buf_cap, v_str != NULL ? v_str : "");
  }
  if (col->type == C_ORM_TYPE_BOOL) {
    unsigned char v_bool = *base;
    return cmn_strcpy_s(out_buf, buf_cap, v_bool != 0u ? "true" : "false");
  }
  out_buf[0] = '\0';
  return CMN_SUCCESS;
}

/**
 * @brief Default metadata-driven row formatter selecting the first string
 * column (or column 0 if none) for `cmn_listbox_t` items.
 * @param meta Non-NULL entity table metadata with `num_columns >= 1`.
 * @param entity Non-NULL entity struct pointer.
 * @param out_buf Destination UTF-8 buffer.
 * @param buf_cap Destination buffer byte capacity.
 * @return CMN_SUCCESS on success, or formatting error code.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_room_default_format_row(const c_orm_table_meta_t *meta, const void *entity,
                            char *out_buf, size_t buf_cap) {
  size_t i;

  for (i = 0u; i < meta->num_columns; ++i) {
    if (meta->columns[i].type == C_ORM_TYPE_STRING) {
      return cmn_room_default_format_cell(meta, entity, i, out_buf, buf_cap);
    }
  }
  return cmn_room_default_format_cell(meta, entity, 0u, out_buf, buf_cap);
}

/**
 * @brief Ensures `tableview` is valid and populates columns from `meta` if the
 * table view currently has 0 columns.
 * @param tableview Target `cmn_tableview_t` handle.
 * @param meta Non-NULL entity table metadata with `num_columns >= 1`.
 * @return CMN_SUCCESS on success, or widget error code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_room_prepare_tableview_columns(
    cmn_tableview_t *tableview, const c_orm_table_meta_t *meta) {
  uint32_t col_count = 0u;
  size_t i;
  cmn_error_e rc;

  rc = cmn_tableview_get_column_count(tableview, &col_count);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (col_count == 0u) {
    for (i = 0u; i < meta->num_columns; ++i) {
      const char *title =
          meta->columns[i].name != NULL ? meta->columns[i].name : "";
      rc = cmn_tableview_add_column(tableview, title, 120);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Dispatches cell formatting through `binding->cell_format_fn` or the
 * default metadata formatter.
 * @param binding Active Room -> table view binding descriptor.
 * @param elem Hydrated entity row pointer.
 * @param col_index Zero-based column index.
 * @param out_buf Destination cell text buffer.
 * @param buf_cap Capacity of `out_buf` in bytes.
 * @return CMN_SUCCESS on success, or formatter error code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_room_dispatch_cell_format(
    const cmn_room_widget_binding_t *binding, const void *elem,
    size_t col_index, char *out_buf, size_t buf_cap) {
  if (binding->cell_format_fn != NULL) {
    return binding->cell_format_fn(binding->meta, elem, col_index,
                                   binding->userdata, out_buf, buf_cap);
  }
  return cmn_room_default_format_cell(binding->meta, elem, col_index, out_buf,
                                      buf_cap);
}

/**
 * @brief Dispatches row formatting through `binding->row_format_fn` or the
 * default metadata formatter.
 * @param binding Active Room -> list box binding descriptor.
 * @param elem Hydrated entity row pointer.
 * @param out_buf Destination item text buffer.
 * @param buf_cap Capacity of `out_buf` in bytes.
 * @return CMN_SUCCESS on success, or formatter error code.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_room_dispatch_row_format(const cmn_room_widget_binding_t *binding,
                             const void *elem, char *out_buf, size_t buf_cap) {
  if (binding->row_format_fn != NULL) {
    return binding->row_format_fn(binding->meta, elem, binding->userdata,
                                  out_buf, buf_cap);
  }
  return cmn_room_default_format_row(binding->meta, elem, out_buf, buf_cap);
}

/**
 * @brief Synchronizes an observed `cfc_room_array_t` snapshot onto a bound
 * `cmn_tableview_t`.
 * @param binding Active Room -> table view binding descriptor.
 * @param arr Observed entity array snapshot (may be NULL when empty).
 * @return CMN_SUCCESS on success, or widget/formatter error code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_room_refresh_tableview(
    const cmn_room_widget_binding_t *binding, const cfc_room_array_t *arr) {
  uint32_t tv_cols = 0u;
  size_t num_rows = 0u;
  size_t num_cols;
  size_t r;
  size_t c;
  char cell_buf[128];
  cmn_error_e rc;

  cmn_tableview_t *tv = (cmn_tableview_t *)binding->live_widget;

  rc = cmn_tableview_get_column_count(tv, &tv_cols);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (arr != NULL && arr->data != NULL) {
    num_rows = arr->length;
  }
  rc = cmn_tableview_set_row_count(tv, (uint32_t)num_rows);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  num_cols = (size_t)tv_cols < binding->meta->num_columns
                 ? (size_t)tv_cols
                 : binding->meta->num_columns;
  for (r = 0u; r < num_rows; ++r) {
    const void *elem = (const void *)((const char *)arr->data +
                                      (r * binding->meta->struct_size));
    for (c = 0u; c < num_cols; ++c) {
      cell_buf[0] = '\0';
      rc = cmn_room_dispatch_cell_format(binding, elem, c, cell_buf,
                                         sizeof(cell_buf));
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      rc = cmn_tableview_set_cell_text(tv, (uint32_t)r, (uint32_t)c, cell_buf);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Synchronizes an observed `cfc_room_array_t` snapshot onto a bound
 * `cmn_listbox_t`.
 * @param binding Active Room -> list box binding descriptor.
 * @param arr Observed entity array snapshot (may be NULL when empty).
 * @return CMN_SUCCESS on success, or widget/formatter error code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_room_refresh_listbox(
    const cmn_room_widget_binding_t *binding, const cfc_room_array_t *arr) {
  size_t num_rows = 0u;
  size_t r;
  char row_buf[256];
  cmn_error_e rc;

  cmn_listbox_t *lb = (cmn_listbox_t *)binding->live_widget;

  rc = cmn_listbox_clear(lb);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (arr != NULL && arr->data != NULL) {
    num_rows = arr->length;
  }
  for (r = 0u; r < num_rows; ++r) {
    const void *elem = (const void *)((const char *)arr->data +
                                      (r * binding->meta->struct_size));
    row_buf[0] = '\0';
    rc = cmn_room_dispatch_row_format(binding, elem, row_buf, sizeof(row_buf));
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    rc = cmn_listbox_add_item(lb, row_buf);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Reactive `cfc_effect_fn` reading the observed Room/Paging signal and
 * refreshing the bound `cmn_tableview_t` or `cmn_listbox_t`.
 * @param userdata Pointer to `cmn_room_widget_binding_t`.
 * @return CFC_OK on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e cmn_room_binding_effect_cb(void *userdata) {
  const cmn_room_widget_binding_t *binding =
      (const cmn_room_widget_binding_t *)userdata;
  cfc_signal_payload_u payload;
  const cfc_room_array_t *arr;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_signal_get(binding->source_signal, &payload);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  arr = (const cfc_room_array_t *)payload.ptr_val;
  if (binding->is_tableview != 0) {
    return cmn_error_map_to_cfc(cmn_room_refresh_tableview(binding, arr));
  }
  return cmn_error_map_to_cfc(cmn_room_refresh_listbox(binding, arr));
}

/**
 * @brief Shared initializer allocating a `cmn_room_widget_binding_t` and
 * attaching its reactive `cfc_effect_t`.
 * @param meta Non-NULL entity table metadata with `num_columns >= 1`.
 * @param owned_cfc_dao Non-NULL if `source_signal` must be unobserved on
 * destroy; NULL when borrowed from `cfc_data_source_t`.
 * @param source_signal Non-NULL `CFC_SIGNAL_TYPE_POINTER` signal.
 * @param tableview Target table view (mutually exclusive with `listbox`).
 * @param listbox Target list box (mutually exclusive with `tableview`).
 * @param cell_format_fn Optional cell formatter.
 * @param row_format_fn Optional row formatter.
 * @param userdata Opaque formatter context.
 * @param out_binding Output receiving created binding handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static CMN_NO_DISCARD cmn_error_e cmn_room_create_widget_binding(
    const c_orm_table_meta_t *meta, cfc_room_dao_t *owned_cfc_dao,
    cfc_signal_t *source_signal, cmn_tableview_t *tableview,
    cmn_listbox_t *listbox, cmn_room_cell_format_fn cell_format_fn,
    cmn_room_row_format_fn row_format_fn, void *userdata,
    cmn_room_widget_binding_t **out_binding) {
  cmn_room_widget_binding_t *binding = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  rc = cmn_calloc(1u, sizeof(cmn_room_widget_binding_t), (void **)&binding);
  if (rc != CMN_SUCCESS) {
    if (owned_cfc_dao != NULL) {
      return cmn_error_combine(rc, cmn_error_map_cfc(cfc_room_dao_unobserve(
                                       owned_cfc_dao, source_signal)));
    }
    return rc;
  }

  binding->meta = meta;
  binding->owned_cfc_dao = owned_cfc_dao;
  binding->source_signal = source_signal;
  binding->is_tableview = (tableview != NULL) ? 1 : 0;
  binding->live_widget =
      (tableview != NULL) ? (void *)tableview : (void *)listbox;
  binding->cell_format_fn = cell_format_fn;
  binding->row_format_fn = row_format_fn;
  binding->userdata = userdata;

  cfc_rc = cfc_effect_create(cmn_room_binding_effect_cb, NULL, binding, NULL,
                             NULL, &binding->effect);
  if (cfc_rc != CFC_OK) {
    if (owned_cfc_dao != NULL) {
      return cmn_error_combine(
          cmn_error_map_cfc(cfc_rc),
          cmn_error_combine(cmn_error_map_cfc(cfc_room_dao_unobserve(
                                owned_cfc_dao, source_signal)),
                            cmn_free((void **)&binding)));
    }
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&binding));
  }

  ((cmn_widget_header_t *)binding->live_widget)->bound_widget_ref =
      &binding->live_widget;
  *out_binding = binding;
  return CMN_SUCCESS;
}

/**
 * @brief Reactively binds `cfc_room_dao_observe_all` onto a native
 * `cmn_tableview_t` so rows and cells auto-refresh on committed Room mutations
 * and sync pulls.
 * @param dao Non-NULL DAO handle.
 * @param array_destructor_fn Optional snapshot destructor forwarded to
 * `cfc_room_dao_observe_all` (may be NULL for flat entity structs).
 * @param tableview Non-NULL target `cmn_tableview_t` (columns are auto-added
 * from `dao` metadata if `tableview` currently has 0 columns).
 * @param cell_format_fn Optional custom cell formatter (NULL uses metadata
 * formatter).
 * @param userdata Opaque user pointer forwarded to `cell_format_fn`.
 * @param out_binding Non-NULL output receiving created binding handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_bind_tableview(
    cmn_room_dao_t *dao, cfc_destructor_fn array_destructor_fn,
    cmn_tableview_t *tableview, cmn_room_cell_format_fn cell_format_fn,
    void *userdata, cmn_room_widget_binding_t **out_binding) {
  cfc_signal_t *sig = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (dao == NULL || tableview == NULL || out_binding == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_room_validate_bind_meta(dao->meta);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_room_prepare_tableview_columns(tableview, dao->meta);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  cfc_rc = cfc_room_dao_observe_all(dao->cfc_dao, array_destructor_fn, &sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_room_create_widget_binding(dao->meta, dao->cfc_dao, sig, tableview,
                                        NULL, cell_format_fn, NULL, userdata,
                                        out_binding);
}

/**
 * @brief Reactively binds `cfc_room_dao_observe_all` onto a native
 * `cmn_listbox_t` so list items auto-refresh on committed Room mutations and
 * sync pulls.
 * @param dao Non-NULL DAO handle.
 * @param array_destructor_fn Optional snapshot destructor forwarded to
 * `cfc_room_dao_observe_all` (may be NULL for flat entity structs).
 * @param listbox Non-NULL target `cmn_listbox_t`.
 * @param row_format_fn Optional custom row formatter (NULL formats the first
 * string column, or column 0).
 * @param userdata Opaque user pointer forwarded to `row_format_fn`.
 * @param out_binding Non-NULL output receiving created binding handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_dao_bind_listbox(cmn_room_dao_t *dao,
                                      cfc_destructor_fn array_destructor_fn,
                                      cmn_listbox_t *listbox,
                                      cmn_room_row_format_fn row_format_fn,
                                      void *userdata,
                                      cmn_room_widget_binding_t **out_binding) {
  cfc_signal_t *sig = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (dao == NULL || listbox == NULL || out_binding == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_room_validate_bind_meta(dao->meta);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  cfc_rc = cfc_room_dao_observe_all(dao->cfc_dao, array_destructor_fn, &sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_room_create_widget_binding(dao->meta, dao->cfc_dao, sig, NULL,
                                        listbox, NULL, row_format_fn, userdata,
                                        out_binding);
}

/**
 * @brief Reactively binds a paginated `cmn_room_paging_t` (`cfc_data_source_t`)
 * onto a native `cmn_tableview_t` so page changes, sorts, filters, Room
 * mutations, and sync pulls auto-refresh the table view.
 * @param paging Non-NULL Room paging handle.
 * @param tableview Non-NULL target `cmn_tableview_t` (columns are auto-added
 * from `dao` metadata if `tableview` currently has 0 columns).
 * @param cell_format_fn Optional custom cell formatter (NULL uses metadata
 * formatter).
 * @param userdata Opaque user pointer forwarded to `cell_format_fn`.
 * @param out_binding Non-NULL output receiving created binding handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_room_paging_bind_tableview(
    cmn_room_paging_t *paging, cmn_tableview_t *tableview,
    cmn_room_cell_format_fn cell_format_fn, void *userdata,
    cmn_room_widget_binding_t **out_binding) {
  cfc_signal_t *sig = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  cfc_rc =
      cfc_data_source_get_data_signal(paging != NULL ? paging->ds : NULL, &sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  if (tableview == NULL || out_binding == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_room_prepare_tableview_columns(tableview, paging->meta);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_room_create_widget_binding(paging->meta, NULL, sig, tableview,
                                        NULL, cell_format_fn, NULL, userdata,
                                        out_binding);
}

/**
 * @brief Reactively binds a paginated `cmn_room_paging_t` (`cfc_data_source_t`)
 * onto a native `cmn_listbox_t` so page changes, sorts, filters, Room
 * mutations, and sync pulls auto-refresh the list box.
 * @param paging Non-NULL Room paging handle.
 * @param listbox Non-NULL target `cmn_listbox_t`.
 * @param row_format_fn Optional custom row formatter (NULL formats the first
 * string column, or column 0).
 * @param userdata Opaque user pointer forwarded to `row_format_fn`.
 * @param out_binding Non-NULL output receiving created binding handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e
cmn_room_paging_bind_listbox(cmn_room_paging_t *paging, cmn_listbox_t *listbox,
                             cmn_room_row_format_fn row_format_fn,
                             void *userdata,
                             cmn_room_widget_binding_t **out_binding) {
  cfc_signal_t *sig = NULL;
  cfc_error_e cfc_rc;

  cfc_rc =
      cfc_data_source_get_data_signal(paging != NULL ? paging->ds : NULL, &sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  if (listbox == NULL || out_binding == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_room_create_widget_binding(paging->meta, NULL, sig, NULL, listbox,
                                        NULL, row_format_fn, userdata,
                                        out_binding);
}

/**
 * @brief Completes teardown of a widget binding after its effect has been
 * destroyed.
 * @param eff_rc Return status from `cfc_effect_destroy`.
 * @param owned_dao Optional DAO owning `sig` (`NULL` for paging bindings).
 * @param sig Observed signal handle.
 * @param inst_ptr Address of the `cmn_room_widget_binding_t *` box to free.
 * @return Combined teardown status.
 */
static CMN_NO_DISCARD cmn_error_e cmn_room_finish_binding_destroy(
    cmn_error_e eff_rc, cfc_room_dao_t *owned_dao, cfc_signal_t *sig,
    cmn_room_widget_binding_t **inst_ptr) {
  if (owned_dao != NULL) {
    return cmn_error_combine(
        eff_rc, cmn_error_combine(
                    cmn_error_map_cfc(cfc_room_dao_unobserve(owned_dao, sig)),
                    cmn_free((void **)inst_ptr)));
  }
  return cmn_error_combine(eff_rc, cmn_free((void **)inst_ptr));
}

/**
 * @brief Destroys a reactive Room -> native widget binding, detaching its
 * effect and unobserving any DAO-owned query signal.
 * @param binding Pointer to the widget binding pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e
cmn_room_widget_binding_destroy(cmn_room_widget_binding_t **binding) {
  cmn_room_widget_binding_t *inst;
  cfc_effect_t *eff;
  cfc_room_dao_t *owned_dao;
  cfc_signal_t *sig;

  if (binding == NULL || *binding == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *binding;
  *binding = NULL;
  if (inst->live_widget != NULL) {
    ((cmn_widget_header_t *)inst->live_widget)->bound_widget_ref = NULL;
    inst->live_widget = NULL;
  }
  eff = inst->effect;
  owned_dao = inst->owned_cfc_dao;
  sig = inst->source_signal;
  inst->effect = NULL;
  inst->owned_cfc_dao = NULL;
  inst->source_signal = NULL;
  return cmn_room_finish_binding_destroy(
      cmn_error_map_cfc(cfc_effect_destroy(&eff)), owned_dao, sig, &inst);
}
