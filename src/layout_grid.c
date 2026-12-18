/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "layout_internal.h"
#include "cmn/layout.h"
#include "cmn/memory.h"
#include "cmn/widget.h"
/* clang-format on */

/**
 * @file layout_grid.c
 * @brief Responsive CSS Grid-inspired 2D layout container and solver.
 */

/**
 * @brief Polymorphic destructor adapter for `cmn_grid_t`.
 * @param ptr Address of the grid pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_grid_adapter(void **ptr) {
  return cmn_grid_destroy((cmn_grid_t **)ptr);
}

/* --- Grid Implementation --- */

/**
 * @brief Initializes a `cmn_grid_item_style_t` with default auto-placement
 * (`row_start = -1`, `col_start = -1`, `row_span = 1`, `col_span = 1`,
 * `justify_self = STRETCH`, `align_self = STRETCH`).
 * @param out_style Pointer to the grid item style struct to initialize.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if `out_style` is NULL.
 */
cmn_error_e cmn_grid_item_style_init(cmn_grid_item_style_t *out_style) {
  if (out_style == NULL) {
    return CMN_ERR_INVAL;
  }
  out_style->row_start = -1;
  out_style->col_start = -1;
  out_style->row_span = 1;
  out_style->col_span = 1;
  out_style->justify_self = CMN_ALIGN_STRETCH;
  out_style->align_self = CMN_ALIGN_STRETCH;
  out_style->margin.top = 0;
  out_style->margin.right = 0;
  out_style->margin.bottom = 0;
  out_style->margin.left = 0;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a responsive CSS Grid-inspired layout container
 * (`cmn_grid_t`).
 * @param out_grid Pointer to store the created grid container.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_create(cmn_grid_t **out_grid) {
  cmn_grid_t *grid = NULL;
  cmn_error_e rc;
  if (out_grid == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_calloc(1, sizeof(cmn_grid_t), (void **)&grid);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  grid->col_tracks[0].unit = CMN_GRID_UNIT_FR;
  grid->col_tracks[0].value = 1.0f;
  grid->col_count = 1;
  grid->effective_col_count = 1;
  *out_grid = grid;
  return cmn_widget_header_init(&grid->base, CMN_WIDGET_KIND_GRID,
                                destroy_grid_adapter);
}

/**
 * @brief Destroys a Grid layout container and frees its memory.
 * @param grid Pointer to the grid container pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_destroy(cmn_grid_t **grid) {
  cmn_error_e rc;
  if (grid == NULL || *grid == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(*grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_free((void **)grid);
}

/**
 * @brief Validates an array of `cmn_grid_track_t` definitions.
 * @param tracks Track array.
 * @param count Number of tracks.
 * @return CMN_SUCCESS if valid, CMN_ERR_INVAL otherwise.
 */
static cmn_error_e validate_grid_tracks(const cmn_grid_track_t *tracks,
                                        size_t count) {
  size_t i;
  if (tracks == NULL || count == 0 || count > CMN_GRID_MAX_TRACKS) {
    return CMN_ERR_INVAL;
  }
  for (i = 0; i < count; ++i) {
    if ((unsigned int)tracks[i].unit > (unsigned int)CMN_GRID_UNIT_MINMAX) {
      return CMN_ERR_INVAL;
    }
    if ((tracks[i].unit == CMN_GRID_UNIT_PX ||
         tracks[i].unit == CMN_GRID_UNIT_FR) &&
        tracks[i].value < 0.0f) {
      return CMN_ERR_INVAL;
    }
    if (tracks[i].unit == CMN_GRID_UNIT_MINMAX &&
        (tracks[i].min_px < 0 || tracks[i].max_px < tracks[i].min_px)) {
      return CMN_ERR_INVAL;
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Defines the explicit column track template (`grid-template-columns`)
 * for a grid container.
 * @param grid The grid container to modify.
 * @param tracks Array of `count` column track definitions.
 * @param count Number of column tracks (`1 .. 32`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_set_columns(cmn_grid_t *grid,
                                 const cmn_grid_track_t *tracks, size_t count) {
  size_t i;
  cmn_error_e rc;
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = validate_grid_tracks(tracks, count);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0; i < count; ++i) {
    grid->col_tracks[i] = tracks[i];
  }
  grid->col_count = count;
  grid->effective_col_count = count;
  grid->auto_fit_min_width = 0;
  return CMN_SUCCESS;
}

/**
 * @brief Defines the explicit row track template (`grid-template-rows`) for a
 * grid container.
 * @param grid The grid container to modify.
 * @param tracks Array of `count` row track definitions.
 * @param count Number of row tracks (`1 .. 32`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_set_rows(cmn_grid_t *grid, const cmn_grid_track_t *tracks,
                              size_t count) {
  size_t i;
  cmn_error_e rc;
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = validate_grid_tracks(tracks, count);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0; i < count; ++i) {
    grid->row_tracks[i] = tracks[i];
  }
  grid->row_count = count;
  return CMN_SUCCESS;
}

/**
 * @brief Configures responsive `repeat(auto-fit, minmax(min_col_width, 1fr))`
 * columns that automatically adjust the number of columns as the container or
 * window is resized.
 * @param grid The grid container to modify.
 * @param min_col_width Minimum column width in pixels (`> 0`).
 * @param max_cols Maximum number of columns (`> 0`, `<= 32`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_set_auto_fit_columns(cmn_grid_t *grid, int min_col_width,
                                          int max_cols) {
  cmn_error_e rc;
  if (min_col_width <= 0 || max_cols <= 0 || max_cols > CMN_GRID_MAX_TRACKS) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  grid->auto_fit_min_width = min_col_width;
  grid->auto_fit_max_cols = max_cols;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the row and column gaps (in pixels) between tracks in a grid
 * container.
 * @param grid The grid container to modify.
 * @param row_gap Vertical gap between rows (`>= 0`).
 * @param column_gap Horizontal gap between columns (`>= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_set_gap(cmn_grid_t *grid, int row_gap, int column_gap) {
  cmn_error_e rc;
  if (row_gap < 0 || column_gap < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  grid->row_gap = row_gap;
  grid->column_gap = column_gap;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the row and column gaps of a grid container.
 * @param grid The grid container to query.
 * @param out_row_gap Output pointer receiving the row gap.
 * @param out_column_gap Output pointer receiving the column gap.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_get_gap(const cmn_grid_t *grid, int *out_row_gap,
                             int *out_column_gap) {
  cmn_error_e rc;
  if (out_row_gap == NULL || out_column_gap == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_row_gap = grid->row_gap;
  *out_column_gap = grid->column_gap;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the inner padding insets of a grid container.
 * @param grid The grid container to modify.
 * @param padding Padding insets (`top`, `right`, `bottom`, `left` >= 0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_set_padding(cmn_grid_t *grid, cmn_edges_t padding) {
  cmn_error_e rc;
  if (padding.top < 0 || padding.right < 0 || padding.bottom < 0 ||
      padding.left < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  grid->padding = padding;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the inner padding insets of a grid container.
 * @param grid The grid container to query.
 * @param out_padding Output pointer receiving the padding insets.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_get_padding(const cmn_grid_t *grid,
                                 cmn_edges_t *out_padding) {
  cmn_error_e rc;
  if (out_padding == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_padding = grid->padding;
  return CMN_SUCCESS;
}

/**
 * @brief Validates a `cmn_grid_item_style_t` structure.
 * @param style Pointer to style to validate.
 * @return CMN_SUCCESS if valid, CMN_ERR_INVAL otherwise.
 */
static cmn_error_e
validate_grid_item_style(const cmn_grid_item_style_t *style) {
  if (style->row_start < -1 || style->col_start < -1 ||
      (unsigned int)style->justify_self > (unsigned int)CMN_ALIGN_CENTER ||
      (unsigned int)style->align_self > (unsigned int)CMN_ALIGN_CENTER ||
      style->margin.top < 0 || style->margin.right < 0 ||
      style->margin.bottom < 0 || style->margin.left < 0) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Adds a child widget to a grid container with optional cell placement /
 * span styling and binds its native parent.
 * @param grid The parent grid container.
 * @param child The child widget to add.
 * @param style Optional pointer to grid item style (if NULL, auto-placement is
 * used).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_add_child(cmn_grid_t *grid, void *child,
                               const cmn_grid_item_style_t *style) {
  cmn_grid_item_style_t resolved_style;
  cmn_error_e rc;

  if (child == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (style != NULL) {
    rc = validate_grid_item_style(style);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    resolved_style = *style;
  } else {
    memset(&resolved_style, 0, sizeof(resolved_style));
    resolved_style.row_start = -1;
    resolved_style.col_start = -1;
    resolved_style.row_span = 1;
    resolved_style.col_span = 1;
    resolved_style.justify_self = CMN_ALIGN_STRETCH;
    resolved_style.align_self = CMN_ALIGN_STRETCH;
  }

  if (grid->child_count >= CMN_LAYOUT_MAX_CHILDREN) {
    return CMN_ERR_NOMEM;
  }

  rc = cmn_widget_set_parent(grid, child);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  grid->children[grid->child_count].widget = child;
  grid->children[grid->child_count].style = resolved_style;
  grid->children[grid->child_count].intrinsic_rect =
      ((const cmn_widget_header_t *)child)->bounds;
  grid->children[grid->child_count].computed_rect =
      grid->children[grid->child_count].intrinsic_rect;
  grid->child_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Updates the grid placement style of an existing child widget in a grid
 * container.
 * @param grid The grid container.
 * @param child The child widget already added to `grid`.
 * @param style New grid item style to apply.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if `child` is not in
 * `grid`, or CMN_ERR_INVAL on invalid arguments.
 */
cmn_error_e cmn_grid_set_child_style(cmn_grid_t *grid, const void *child,
                                     const cmn_grid_item_style_t *style) {
  size_t i;
  cmn_error_e rc;
  if (child == NULL || style == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = validate_grid_item_style(style);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0; i < grid->child_count; ++i) {
    if (grid->children[i].widget == child) {
      grid->children[i].style = *style;
      return CMN_SUCCESS;
    }
  }
  return CMN_ERR_NOT_FOUND;
}

/**
 * @brief Retrieves the computed bounding rectangle of a child widget inside a
 * grid container.
 * @param grid The grid container.
 * @param child The child widget to query.
 * @param out_rect Output pointer receiving the computed `cmn_rect_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if `child` is not in
 * `grid`, or CMN_ERR_INVAL on NULL arguments.
 */
cmn_error_e cmn_grid_get_child_rect(const cmn_grid_t *grid, const void *child,
                                    cmn_rect_t *out_rect) {
  size_t i;
  cmn_error_e rc;
  if (child == NULL || out_rect == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0; i < grid->child_count; ++i) {
    if (grid->children[i].widget == child) {
      *out_rect = grid->children[i].computed_rect;
      return CMN_SUCCESS;
    }
  }
  return CMN_ERR_NOT_FOUND;
}

/**
 * @brief Registers a responsive breakpoint rule on a grid container that
 * overrides the number of equal-width (`1fr`) columns when `available_width <=
 * max_width`.
 * @param grid The grid container to configure.
 * @param max_width Maximum container width in pixels for this breakpoint (`>
 * 0`).
 * @param col_count Number of columns (`1 .. 32`) when width `<= max_width`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_add_breakpoint(cmn_grid_t *grid, int max_width,
                                    size_t col_count) {
  cmn_error_e rc;
  if (max_width <= 0 || col_count == 0 || col_count > CMN_GRID_MAX_TRACKS) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (grid->breakpoint_count >= CMN_LAYOUT_MAX_BREAKPOINTS) {
    return CMN_ERR_NOMEM;
  }
  grid->breakpoints[grid->breakpoint_count].max_width = max_width;
  grid->breakpoints[grid->breakpoint_count].col_count = col_count;
  grid->breakpoint_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the effective number of columns after the most recent layout
 * pass.
 * @param grid The grid container to query.
 * @param out_col_count Output pointer receiving the active column count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_get_effective_columns(const cmn_grid_t *grid,
                                           size_t *out_col_count) {
  cmn_error_e rc;
  if (out_col_count == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_col_count = grid->effective_col_count;
  return CMN_SUCCESS;
}

/**
 * @brief Computes the responsive CSS Grid layout for the given available width
 * and height, updating all child rectangles, nested layout containers, and
 * native widget bounds.
 * @param grid The grid container to layout.
 * @param available_width Available width in pixels (`>= 0`).
 * @param available_height Available height in pixels (`>= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_grid_compute_layout(cmn_grid_t *grid, int available_width,
                                    int available_height) {
  cmn_grid_track_t active_cols[CMN_GRID_MAX_TRACKS];
  cmn_grid_track_t active_rows[CMN_GRID_MAX_TRACKS];
  size_t num_cols;
  size_t num_rows;
  int inner_w;
  int inner_h;
  int best_bp_width = 0;
  size_t bp_cols = 0;
  size_t i;
  size_t r;
  size_t c;
  int item_row[CMN_LAYOUT_MAX_CHILDREN];
  int item_col[CMN_LAYOUT_MAX_CHILDREN];
  int item_rspan[CMN_LAYOUT_MAX_CHILDREN];
  int item_cspan[CMN_LAYOUT_MAX_CHILDREN];
  int col_intrinsic[CMN_GRID_MAX_TRACKS];
  int row_intrinsic[CMN_GRID_MAX_TRACKS];
  int col_sizes[CMN_GRID_MAX_TRACKS];
  int col_offsets[CMN_GRID_MAX_TRACKS];
  int row_sizes[CMN_GRID_MAX_TRACKS];
  int row_offsets[CMN_GRID_MAX_TRACKS];
  unsigned char occupied[CMN_GRID_MAX_TRACKS][CMN_GRID_MAX_TRACKS];
  cmn_error_e rc;

  if (available_width < 0 || available_height < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(grid, CMN_WIDGET_KIND_GRID);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  grid->base.bounds.width = available_width;
  grid->base.bounds.height = available_height;

  inner_w = available_width - grid->padding.left - grid->padding.right;
  inner_h = available_height - grid->padding.top - grid->padding.bottom;
  if (inner_w < 0) {
    inner_w = 0;
  }
  if (inner_h < 0) {
    inner_h = 0;
  }

  /* 1. Determine active column tracks (breakpoints -> auto-fit -> explicit) */
  for (i = 0; i < grid->breakpoint_count; ++i) {
    if (available_width <= grid->breakpoints[i].max_width) {
      if (best_bp_width == 0 ||
          grid->breakpoints[i].max_width < best_bp_width) {
        best_bp_width = grid->breakpoints[i].max_width;
        bp_cols = grid->breakpoints[i].col_count;
      }
    }
  }

  if (bp_cols > 0) {
    num_cols = bp_cols;
    for (i = 0; i < num_cols; ++i) {
      active_cols[i].unit = CMN_GRID_UNIT_FR;
      active_cols[i].value = 1.0f;
      active_cols[i].min_px = 0;
      active_cols[i].max_px = 0;
    }
  } else if (grid->auto_fit_min_width > 0) {
    int denom = grid->auto_fit_min_width + grid->column_gap;
    int fit = (inner_w + grid->column_gap) / denom;
    if (fit < 1) {
      fit = 1;
    }
    if (fit > grid->auto_fit_max_cols) {
      fit = grid->auto_fit_max_cols;
    }
    num_cols = (size_t)fit;
    for (i = 0; i < num_cols; ++i) {
      active_cols[i].unit = CMN_GRID_UNIT_FR;
      active_cols[i].value = 1.0f;
      active_cols[i].min_px = 0;
      active_cols[i].max_px = 0;
    }
  } else {
    num_cols = grid->col_count;
    for (i = 0; i < num_cols; ++i) {
      active_cols[i] = grid->col_tracks[i];
    }
  }
  grid->effective_col_count = num_cols;

  if (grid->child_count == 0) {
    return CMN_SUCCESS;
  }

  for (r = 0; r < CMN_GRID_MAX_TRACKS; ++r) {
    col_intrinsic[r] = 0;
    row_intrinsic[r] = 0;
    for (c = 0; c < CMN_GRID_MAX_TRACKS; ++c) {
      occupied[r][c] = 0;
    }
  }

  /* 2. Place items (explicit and auto-placement) and find required rows */
  num_rows = (grid->row_count > 0) ? grid->row_count : 1;
  {
    size_t auto_r = 0;
    size_t auto_c = 0;

    for (i = 0; i < grid->child_count; ++i) {
      const cmn_grid_item_style_t *st = &grid->children[i].style;
      int rs = (st->row_span > 0) ? st->row_span : 1;
      int cs = (st->col_span > 0) ? st->col_span : 1;
      int placed_r = st->row_start;
      int placed_c = st->col_start;
      size_t rr;
      size_t cc;

      if (cs > (int)num_cols) {
        cs = (int)num_cols;
      }

      if (placed_r < 0 || placed_c < 0) {
        int found = 0;
        while (!found && auto_r < CMN_GRID_MAX_TRACKS) {
          if (auto_c + (size_t)cs > num_cols) {
            auto_r++;
            auto_c = 0;
          } else {
            int collision = 0;
            for (rr = auto_r;
                 rr < auto_r + (size_t)rs && rr < CMN_GRID_MAX_TRACKS; ++rr) {
              for (cc = auto_c; cc < auto_c + (size_t)cs; ++cc) {
                if (occupied[rr][cc]) {
                  collision = 1;
                }
              }
            }
            if (!collision) {
              placed_r = (int)auto_r;
              placed_c = (int)auto_c;
              found = 1;
            } else {
              auto_c++;
            }
          }
        }
        if (!found) {
          placed_r = (int)(CMN_GRID_MAX_TRACKS - 1);
          placed_c = 0;
        }
      } else if (placed_c + cs > (int)num_cols) {
        placed_c = (int)num_cols - cs;
      }

      if (placed_r + rs > CMN_GRID_MAX_TRACKS) {
        rs = CMN_GRID_MAX_TRACKS - placed_r;
      }

      for (rr = (size_t)placed_r; rr < (size_t)(placed_r + rs); ++rr) {
        for (cc = (size_t)placed_c; cc < (size_t)(placed_c + cs); ++cc) {
          occupied[rr][cc] = 1;
        }
      }

      if ((size_t)(placed_r + rs) > num_rows) {
        num_rows = (size_t)(placed_r + rs);
      }

      item_row[i] = placed_r;
      item_col[i] = placed_c;
      item_rspan[i] = rs;
      item_cspan[i] = cs;
    }
  }

  for (r = 0; r < num_rows; ++r) {
    if (r < grid->row_count) {
      active_rows[r] = grid->row_tracks[r];
    } else {
      active_rows[r].unit = CMN_GRID_UNIT_AUTO;
      active_rows[r].value = 0.0f;
      active_rows[r].min_px = 0;
      active_rows[r].max_px = 0;
    }
  }

  /* 3. Compute intrinsic track maxima for AUTO tracks */
  for (i = 0; i < grid->child_count; ++i) {
    const cmn_rect_t *intr = &grid->children[i].intrinsic_rect;
    const cmn_grid_item_style_t *st = &grid->children[i].style;
    int w_need = intr->width + st->margin.left + st->margin.right;
    int h_need = intr->height + st->margin.top + st->margin.bottom;

    if (item_cspan[i] == 1 && w_need > col_intrinsic[item_col[i]]) {
      col_intrinsic[item_col[i]] = w_need;
    }
    if (item_rspan[i] == 1 && h_need > row_intrinsic[item_row[i]]) {
      row_intrinsic[item_row[i]] = h_need;
    }
  }

  /* 4. Resolve column and row track sizes & offsets */
  grid->effective_col_count = num_cols;
  {
    size_t axis;
    for (axis = 0u; axis < 2u; ++axis) {
      const cmn_grid_track_t *tracks = (axis == 0u) ? active_cols : active_rows;
      size_t count = (axis == 0u) ? num_cols : num_rows;
      int avail_space = (axis == 0u) ? inner_w : inner_h;
      int gap = (axis == 0u) ? grid->column_gap : grid->row_gap;
      const int *intrinsic_max = (axis == 0u) ? col_intrinsic : row_intrinsic;
      int cursor = (axis == 0u) ? grid->padding.left : grid->padding.top;
      int *out_sizes = (axis == 0u) ? col_sizes : row_sizes;
      int *out_offsets = (axis == 0u) ? col_offsets : row_offsets;
      int used = (count > 1u) ? ((int)(count - 1u) * gap) : 0;
      float total_fr = 0.0f;
      int rem;

      for (i = 0u; i < count; ++i) {
        switch (tracks[i].unit) {
        case CMN_GRID_UNIT_PX:
          out_sizes[i] = (int)tracks[i].value;
          used += out_sizes[i];
          break;
        case CMN_GRID_UNIT_AUTO:
          out_sizes[i] = intrinsic_max[i];
          used += out_sizes[i];
          break;
        case CMN_GRID_UNIT_MINMAX:
          out_sizes[i] = tracks[i].min_px;
          used += out_sizes[i];
          total_fr += 1.0f;
          break;
        default:
          out_sizes[i] = 0;
          total_fr += (tracks[i].value > 0.0f) ? tracks[i].value : 1.0f;
          break;
        }
      }

      rem = avail_space - used;
      if (rem > 0 && total_fr > 0.0f) {
        int distributed = 0;
        size_t last_fr_idx = 0u;
        for (i = 0u; i < count; ++i) {
          if (tracks[i].unit == CMN_GRID_UNIT_FR ||
              tracks[i].unit == CMN_GRID_UNIT_MINMAX) {
            last_fr_idx = i;
          }
        }
        for (i = 0u; i < count; ++i) {
          if (tracks[i].unit == CMN_GRID_UNIT_FR ||
              tracks[i].unit == CMN_GRID_UNIT_MINMAX) {
            float weight =
                (tracks[i].unit == CMN_GRID_UNIT_FR && tracks[i].value > 0.0f)
                    ? tracks[i].value
                    : 1.0f;
            int share = (i == last_fr_idx)
                            ? (rem - distributed)
                            : (int)(((float)rem * weight) / total_fr);
            distributed += share;
            out_sizes[i] += share;
            if (tracks[i].unit == CMN_GRID_UNIT_MINMAX &&
                tracks[i].max_px > 0 && out_sizes[i] > tracks[i].max_px) {
              out_sizes[i] = tracks[i].max_px;
            }
          }
        }
      }

      for (i = 0u; i < count; ++i) {
        out_offsets[i] = cursor;
        cursor += out_sizes[i] + gap;
      }
    }
  }

  /* 5. Compute each child's bounding rectangle within its spanned cell(s) */
  for (i = 0; i < grid->child_count; ++i) {
    const cmn_rect_t *intr = &grid->children[i].intrinsic_rect;
    const cmn_grid_item_style_t *st = &grid->children[i].style;
    int r0 = item_row[i];
    int c0 = item_col[i];
    int rs = item_rspan[i];
    int cs = item_cspan[i];
    int cell_x = col_offsets[c0];
    int cell_y = row_offsets[r0];
    int cell_w = 0;
    int cell_h = 0;
    int s_idx;
    int avail_w;
    int avail_h;
    int final_w = intr->width;
    int final_h = intr->height;
    int final_x;
    int final_y;
    cmn_rect_t rect;

    for (s_idx = 0; s_idx < cs; ++s_idx) {
      cell_w += col_sizes[c0 + s_idx];
      if (s_idx > 0) {
        cell_w += grid->column_gap;
      }
    }
    for (s_idx = 0; s_idx < rs; ++s_idx) {
      cell_h += row_sizes[r0 + s_idx];
      if (s_idx > 0) {
        cell_h += grid->row_gap;
      }
    }

    avail_w = cell_w - st->margin.left - st->margin.right;
    avail_h = cell_h - st->margin.top - st->margin.bottom;
    if (avail_w < 0) {
      avail_w = 0;
    }
    if (avail_h < 0) {
      avail_h = 0;
    }

    final_x = cell_x + st->margin.left;
    if (st->justify_self == CMN_ALIGN_STRETCH ||
        st->justify_self == CMN_ALIGN_AUTO) {
      final_w = avail_w;
    } else if (st->justify_self == CMN_ALIGN_FLEX_END) {
      final_x = cell_x + cell_w - st->margin.right - final_w;
    } else if (st->justify_self == CMN_ALIGN_CENTER) {
      final_x = cell_x + st->margin.left + (avail_w - final_w) / 2;
    }

    final_y = cell_y + st->margin.top;
    if (st->align_self == CMN_ALIGN_STRETCH ||
        st->align_self == CMN_ALIGN_AUTO) {
      final_h = avail_h;
    } else if (st->align_self == CMN_ALIGN_FLEX_END) {
      final_y = cell_y + cell_h - st->margin.bottom - final_h;
    } else if (st->align_self == CMN_ALIGN_CENTER) {
      final_y = cell_y + st->margin.top + (avail_h - final_h) / 2;
    }

    rect.x = final_x;
    rect.y = final_y;
    rect.width = final_w;
    rect.height = final_h;
    if (grid->is_rtl != CMN_FALSE) {
      rect.x = available_width - rect.x - rect.width;
    }

    grid->children[i].computed_rect = rect;
    rc = cmn_layout_apply_child(grid->children[i].widget, rect);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

  return CMN_SUCCESS;
}
