#ifndef ROOM_EXAMPLE_APP_H
#define ROOM_EXAMPLE_APP_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/layout.h"
#include "cmn/room.h"
#include "cmn/widget.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file room_app.h
 * @brief Room ORM task entity, cdd-c JSON offline sync, reactive paging table
 * binding, and responsive Grid/Flexbox workflow declarations.
 */

/**
 * @defgroup example_room Room ORM Example
 * @brief Room ORM Example module.
 * @{
 */

/**
 * @brief Task entity structure mapped to the `tasks` SQLite table.
 */
struct task_s {
  int32_t id;  /**< Primary key task ID. */
  char *title; /**< Task title string. */
};

/**
 * @brief Executes the Room ORM example workflow (create table, bind reactive
 * paginated `cmn_tableview_t`, insert local task, serialize via `cdd-c` JSON,
 * run offline-first `cmn_room_sync_run`, query task by ID, and compute
 * responsive CSS Grid and Flexbox layout).
 * @param out_found_id Non-NULL output pointer receiving the queried task ID.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e room_example_run(int32_t *out_found_id);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* ROOM_EXAMPLE_APP_H */
