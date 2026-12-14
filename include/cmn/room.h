#ifndef CMN_ROOM_H
#define CMN_ROOM_H

/* clang-format off */
#include <stddef.h>
#include "cmn/error.h"
#include "cmn/types.h"
#include "cmn/widget.h"
#include "c_orm_db.h"
#include "c_orm_meta.h"
#include "c_abstract_http/http_types.h"
#include "cfc/data_source.h"
#include "cfc/room_dao.h"
#include "cfc/room_db.h"
#include "cfc/room_invalidation.h"
#include "cfc/room_paging.h"
#include "cfc/room_sync.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file room.h
 * @brief Room-like consistency, reactive DAO observation, paging, and
 * offline-first synchronization over c-frontend-core, c-orm, c-abstract-http,
 * and cdd-c JSON codecs.
 */

/**
 * @defgroup cmn_room Room ORM, Sync, and Paging
 * @brief Room ORM, reactive invalidation, cdd-c JSON offline sync, and native
 * widget paging bindings.
 * @{
 */

/** @brief Opaque handle for a Room database connection. */
typedef struct cmn_room_db_s cmn_room_db_t;

/** @brief Opaque handle for a Room Data Access Object (DAO). */
typedef struct cmn_room_dao_s cmn_room_dao_t;

/** @brief Opaque handle for a Room offline-first synchronization engine. */
typedef struct cmn_room_sync_s cmn_room_sync_t;

/** @brief Opaque handle for a Room paginated DataSource bridge. */
typedef struct cmn_room_paging_s cmn_room_paging_t;

/** @brief Opaque handle for a reactive Room -> native widget data binding. */
typedef struct cmn_room_widget_binding_s cmn_room_widget_binding_t;

/**
 * @brief Custom cell text formatter callback for Room -> `cmn_tableview_t`
 * bindings.
 * @param meta Entity table metadata bound to the DAO.
 * @param entity Hydrated entity struct pointer for the current row.
 * @param col_index Zero-based column index being formatted.
 * @param userdata Opaque caller context supplied when binding.
 * @param out_buf Destination NUL-terminated UTF-8 cell buffer.
 * @param buf_cap Capacity of `out_buf` in bytes.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef CMN_NO_DISCARD cmn_error_e (*cmn_room_cell_format_fn)(
    const c_orm_table_meta_t *meta, const void *entity, size_t col_index,
    void *userdata, char *out_buf, size_t buf_cap);

/**
 * @brief Custom row text formatter callback for Room -> `cmn_listbox_t`
 * bindings.
 * @param meta Entity table metadata bound to the DAO.
 * @param entity Hydrated entity struct pointer for the current row.
 * @param userdata Opaque caller context supplied when binding.
 * @param out_buf Destination NUL-terminated UTF-8 item buffer.
 * @param buf_cap Capacity of `out_buf` in bytes.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef CMN_NO_DISCARD
    cmn_error_e (*cmn_room_row_format_fn)(const c_orm_table_meta_t *meta,
                                          const void *entity, void *userdata,
                                          char *out_buf, size_t buf_cap);

/* --- Room Database Lifecycle, Transactions & Invalidation --- */

/**
 * @brief Creates and initializes a Room database backed by SQLite.
 * @param db_path File path to the SQLite database (or `":memory:"`).
 * @param out_db Output pointer to the initialized Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_create(const char *db_path,
                                              cmn_room_db_t **out_db);

/**
 * @brief Opens a SQLite-backed Room database using a full `cfc_room_config_t`
 * descriptor (schema migrations, WAL, foreign keys, UI dispatcher).
 * @param config Non-NULL Room configuration descriptor.
 * @param out_db Output pointer to the initialized Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_open(const cfc_room_config_t *config,
                                            cmn_room_db_t **out_db);

/**
 * @brief Wraps an existing `c_orm_db_t` connection inside a Room database
 * handle.
 * @param existing_orm_db Connected `c_orm_db_t` handle with non-NULL vtable.
 * @param config Optional configuration descriptor (may be NULL).
 * @param out_db Output pointer receiving the wrapped Room database handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_wrap_orm(c_orm_db_t *existing_orm_db,
                                                const cfc_room_config_t *config,
                                                cmn_room_db_t **out_db);

/**
 * @brief Destroys a Room database and closes its underlying connection.
 * @param db Pointer to the Room database pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_destroy(cmn_room_db_t **db);

/**
 * @brief Retrieves the underlying `cfc_room_db_t *` handle.
 * @param db Non-NULL Room database handle.
 * @param out_cfc_db Non-NULL output pointer receiving borrowed `cfc_room_db_t
 * *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_get_cfc(const cmn_room_db_t *db,
                                               cfc_room_db_t **out_cfc_db);

/**
 * @brief Executes a raw SQL query (e.g. `CREATE TABLE`) on the Room database.
 * @param db The Room database.
 * @param sql The raw SQL string to execute.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_execute(cmn_room_db_t *db,
                                               const char *sql);

/**
 * @brief Begins an outer SQL transaction or nested savepoint, deferring
 * reactive invalidation flushes until outermost commit.
 * @param db The Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_begin_transaction(cmn_room_db_t *db);

/**
 * @brief Commits the active savepoint or outermost transaction and flushes
 * coalesced table invalidations.
 * @param db The Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_commit_transaction(cmn_room_db_t *db);

/**
 * @brief Rolls back the active savepoint or outer transaction and discards
 * pending table invalidation bits from that scope.
 * @param db The Room database.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_db_rollback_transaction(cmn_room_db_t *db);

/**
 * @brief Marks `table_name` dirty in the database's `InvalidationTracker`.
 * @param db The Room database.
 * @param table_name Mutated table identifier string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_room_invalidation_notify_table(cmn_room_db_t *db, const char *table_name);

/**
 * @brief Obtains the borrowed monotonic `INT64` reactive table version signal
 * for `table_name`.
 * @param db The Room database.
 * @param table_name Table identifier string.
 * @param out_version_signal Output receiving borrowed `cfc_signal_t *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_invalidation_get_table_signal(
    cmn_room_db_t *db, const char *table_name,
    cfc_signal_t **out_version_signal);

/* --- Room Data Access Object (DAO) & Reactive Queries --- */

/**
 * @brief Creates a Data Access Object (DAO) for a specific entity metadata.
 * @param db The Room database.
 * @param meta The c-orm table metadata describing the entity.
 * @param out_dao Output pointer to the created DAO.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_create(cmn_room_db_t *db,
                                               const c_orm_table_meta_t *meta,
                                               cmn_room_dao_t **out_dao);

/**
 * @brief Destroys a DAO and detaches any observed signals owned by it.
 * @param dao Pointer to the DAO pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_destroy(cmn_room_dao_t **dao);

/**
 * @brief Retrieves the underlying `cfc_room_dao_t *` handle.
 * @param dao Non-NULL DAO handle.
 * @param out_cfc_dao Non-NULL output pointer receiving borrowed `cfc_room_dao_t
 * *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_get_cfc(const cmn_room_dao_t *dao,
                                                cfc_room_dao_t **out_cfc_dao);

/**
 * @brief Inserts an entity using the DAO and notifies `InvalidationTracker`.
 * @param dao The DAO.
 * @param entity Pointer to the C struct representing the entity.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_insert(cmn_room_dao_t *dao,
                                               const void *entity);

/**
 * @brief Upserts an entity row using the DAO and notifies
 * `InvalidationTracker`.
 * @param dao The DAO.
 * @param entity Pointer to the C struct representing the entity.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_upsert(cmn_room_dao_t *dao,
                                               const void *entity);

/**
 * @brief Updates an existing entity row by primary key and notifies
 * `InvalidationTracker`.
 * @param dao The DAO.
 * @param entity Pointer to the C struct with updated fields.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_update(cmn_room_dao_t *dao,
                                               const void *entity);

/**
 * @brief Deletes an entity row by its `int32_t` primary key and notifies
 * `InvalidationTracker`.
 * @param dao The DAO.
 * @param id Primary key integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_delete_by_id_int32(cmn_room_dao_t *dao,
                                                           int32_t id);

/**
 * @brief Finds an entity by its `int32_t` primary key.
 * @param dao The DAO.
 * @param id The primary key ID.
 * @param out_entity Pointer to the C struct to populate.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, error code
 * otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_find_by_id_int32(cmn_room_dao_t *dao,
                                                         int32_t id,
                                                         void *out_entity);

/**
 * @brief Hydrates all rows from `dao`'s table into a `cfc_room_array_t`.
 * @param dao The DAO.
 * @param out_array Zero-initialized `cfc_room_array_t` output (free via
 * `cmn_room_array_free`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_find_all(cmn_room_dao_t *dao,
                                                 cfc_room_array_t *out_array);

/**
 * @brief Counts the total number of rows currently stored in `dao`'s table.
 * @param dao The DAO.
 * @param out_count Output pointer receiving the row count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_count(cmn_room_dao_t *dao,
                                              size_t *out_count);

/**
 * @brief Releases dynamically allocated column strings/blobs/relations inside a
 * single hydrated entity struct.
 * @param meta Table metadata describing `entity`.
 * @param entity Pointer to hydrated entity struct (NULL is a safe no-op).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_room_entity_free_fields(const c_orm_table_meta_t *meta, void *entity);

/**
 * @brief Releases all element allocations and the contiguous buffer of a
 * `cfc_room_array_t`.
 * @param meta Table metadata describing array elements.
 * @param array Pointer to a `cfc_room_array_t` (NULL is a safe no-op).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_array_free(const c_orm_table_meta_t *meta,
                                               cfc_room_array_t *array);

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
CMN_NO_DISCARD cmn_error_e cmn_room_dao_observe_all(
    cmn_room_dao_t *dao, cfc_destructor_fn array_destructor_fn,
    cfc_signal_t **out_array_signal);

/**
 * @brief Unsubscribes and destroys a live observed query signal previously
 * created on `dao`.
 * @param dao The DAO.
 * @param observed_signal Observed signal handle returned by
 * `cmn_room_dao_observe_all`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_room_dao_unobserve(cmn_room_dao_t *dao, cfc_signal_t *observed_signal);

/* --- Offline-First Synchronization & cdd-c Struct <-> JSON Codecs --- */

/**
 * @brief Synchronizes local entities bidirectionally with a REST endpoint via
 * `cfc_room_dao_sync` (`c-orm` + `c-abstract-http` + `cdd-c` JSON codecs).
 * @param dao The DAO.
 * @param http_client The HTTP client instance from c-abstract-http.
 * @param sync_url The REST collection endpoint URL.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_dao_sync(cmn_room_dao_t *dao,
                                             struct HttpClient *http_client,
                                             const char *sync_url);

/**
 * @brief Creates a persistent offline-first synchronization engine attached to
 * `dao` (outbox mutation tracking, cursor/ETag delta pulls, conflict
 * resolution, OAuth2 refresh, and `cdd-c` JSON codecs).
 * @param dao Non-NULL DAO handle with at least one primary key column.
 * @param config Non-NULL synchronization configuration.
 * @param out_sync Output receiving created `cmn_room_sync_t *` handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_room_sync_create(cmn_room_dao_t *dao, const cfc_room_sync_config_t *config,
                     cmn_room_sync_t **out_sync);

/**
 * @brief Detaches and destroys a `cmn_room_sync_t` synchronization engine.
 * @param sync Pointer to the sync handle pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_sync_destroy(cmn_room_sync_t **sync);

/**
 * @brief Retrieves the underlying `cfc_room_sync_t *` handle.
 * @param sync Non-NULL sync handle.
 * @param out_cfc_sync Non-NULL output receiving borrowed `cfc_room_sync_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_sync_get_cfc(
    const cmn_room_sync_t *sync, cfc_room_sync_t **out_cfc_sync);

/**
 * @brief Executes a full bidirectional sync cycle (`push` outbox followed by
 * `pull` delta pages).
 * @param sync Non-NULL sync engine handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_sync_run(cmn_room_sync_t *sync);

/**
 * @brief Pushes all pending local outbox mutations to the remote REST endpoint.
 * @param sync Non-NULL sync engine handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_sync_push(cmn_room_sync_t *sync);

/**
 * @brief Pulls remote delta pages and batch-upserts them inside a Room
 * transaction.
 * @param sync Non-NULL sync engine handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_sync_pull(cmn_room_sync_t *sync);

/**
 * @brief Queries the count of pending unpushed dirty rows in the sync outbox.
 * @param sync Non-NULL sync engine handle.
 * @param out_count Non-NULL output receiving pending dirty row count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_room_sync_get_pending_count(cmn_room_sync_t *sync, size_t *out_count);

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
CMN_NO_DISCARD cmn_error_e cmn_room_json_entity_to_string(
    const c_orm_table_meta_t *meta, const cfc_room_json_codec_t *codec,
    const void *entity, char **out_json);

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
CMN_NO_DISCARD cmn_error_e cmn_room_json_entity_from_string(
    const c_orm_table_meta_t *meta, const cfc_room_json_codec_t *codec,
    const char *json_str, void *out_entity);

/* --- Room Paging DataSource & Native Widget Reactive Bindings --- */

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
CMN_NO_DISCARD cmn_error_e cmn_room_paging_create(
    cmn_room_dao_t *dao, uint32_t page_size, cfc_data_source_t **out_ds,
    cmn_room_paging_t **out_paging);

/**
 * @brief Destroys a `cmn_room_paging_t` bridge and its managed
 * `cfc_data_source_t`.
 * @param paging Pointer to the paging handle pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_paging_destroy(cmn_room_paging_t **paging);

/**
 * @brief Re-executes the active paginated query on `paging`.
 * @param paging Non-NULL Room paging handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_room_paging_reload(cmn_room_paging_t *paging);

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
CMN_NO_DISCARD cmn_error_e cmn_room_dao_bind_tableview(
    cmn_room_dao_t *dao, cfc_destructor_fn array_destructor_fn,
    cmn_tableview_t *tableview, cmn_room_cell_format_fn cell_format_fn,
    void *userdata, cmn_room_widget_binding_t **out_binding);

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
CMN_NO_DISCARD cmn_error_e cmn_room_dao_bind_listbox(
    cmn_room_dao_t *dao, cfc_destructor_fn array_destructor_fn,
    cmn_listbox_t *listbox, cmn_room_row_format_fn row_format_fn,
    void *userdata, cmn_room_widget_binding_t **out_binding);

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
CMN_NO_DISCARD cmn_error_e cmn_room_paging_bind_tableview(
    cmn_room_paging_t *paging, cmn_tableview_t *tableview,
    cmn_room_cell_format_fn cell_format_fn, void *userdata,
    cmn_room_widget_binding_t **out_binding);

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
CMN_NO_DISCARD cmn_error_e cmn_room_paging_bind_listbox(
    cmn_room_paging_t *paging, cmn_listbox_t *listbox,
    cmn_room_row_format_fn row_format_fn, void *userdata,
    cmn_room_widget_binding_t **out_binding);

/**
 * @brief Destroys a reactive Room -> native widget binding, detaching its
 * effect and unobserving any DAO-owned query signal.
 * @param binding Pointer to the widget binding pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_room_widget_binding_destroy(cmn_room_widget_binding_t **binding);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_ROOM_H */
