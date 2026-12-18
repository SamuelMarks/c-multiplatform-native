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
 * @file layout_flex.c
 * @brief Responsive CSS Flexbox-inspired layout container and solver.
 */

/**
 * @brief Polymorphic destructor adapter for `cmn_flex_t`.
 * @param ptr Address of the flex pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_flex_adapter(void **ptr) {
  return cmn_flex_destroy((cmn_flex_t **)ptr);
}

/* --- Flexbox Implementation --- */

/**
 * @brief Initializes a `cmn_flex_item_style_t` with standard CSS-like defaults
 * (`flex_grow = 0`, `flex_shrink = 1`, `flex_basis = 0`, `align_self = AUTO`).
 * @param out_style Pointer to the style struct to initialize.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if `out_style` is NULL.
 */
cmn_error_e cmn_flex_item_style_init(cmn_flex_item_style_t *out_style) {
  if (out_style == NULL) {
    return CMN_ERR_INVAL;
  }
  out_style->flex_grow = 0.0f;
  out_style->flex_shrink = 1.0f;
  out_style->flex_basis = 0;
  out_style->min_width = 0;
  out_style->min_height = 0;
  out_style->max_width = 0;
  out_style->max_height = 0;
  out_style->align_self = CMN_ALIGN_AUTO;
  out_style->margin.top = 0;
  out_style->margin.right = 0;
  out_style->margin.bottom = 0;
  out_style->margin.left = 0;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a responsive Flexbox layout container (`cmn_flex_t`).
 * @param out_flex Pointer to store the created flex container.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_create(cmn_flex_t **out_flex) {
  cmn_flex_t *flex = NULL;
  cmn_error_e rc;
  if (out_flex == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_calloc(1, sizeof(cmn_flex_t), (void **)&flex);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->direction = CMN_FLEX_ROW;
  flex->active_dir = CMN_FLEX_ROW;
  flex->wrap = CMN_FLEX_NOWRAP;
  flex->active_wrap = CMN_FLEX_NOWRAP;
  flex->justify = CMN_JUSTIFY_FLEX_START;
  flex->align_items = CMN_ALIGN_STRETCH;
  *out_flex = flex;
  return cmn_widget_header_init(&flex->base, CMN_WIDGET_KIND_FLEX,
                                destroy_flex_adapter);
}

/**
 * @brief Destroys a Flexbox layout container and frees its memory.
 * @param flex Pointer to the flex container pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_destroy(cmn_flex_t **flex) {
  cmn_error_e rc;
  if (flex == NULL || *flex == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(*flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_free((void **)flex);
}

/**
 * @brief Sets the main-axis direction of a flex container.
 * @param flex The flex container to modify.
 * @param direction The desired `cmn_flex_direction_e`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_set_direction(cmn_flex_t *flex,
                                   cmn_flex_direction_e direction) {
  cmn_error_e rc;
  if ((unsigned int)direction > (unsigned int)CMN_FLEX_COLUMN_REVERSE) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->direction = direction;
  flex->active_dir = direction;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the configured (or active responsive) main-axis direction of a
 * flex container.
 * @param flex The flex container to query.
 * @param out_direction Output pointer receiving the direction.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_get_direction(const cmn_flex_t *flex,
                                   cmn_flex_direction_e *out_direction) {
  cmn_error_e rc;
  if (out_direction == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_direction = flex->active_dir;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the line-wrapping mode of a flex container.
 * @param flex The flex container to modify.
 * @param wrap The desired `cmn_flex_wrap_e`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_set_wrap(cmn_flex_t *flex, cmn_flex_wrap_e wrap) {
  cmn_error_e rc;
  if ((unsigned int)wrap > (unsigned int)CMN_FLEX_WRAP_REVERSE) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->wrap = wrap;
  flex->active_wrap = wrap;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the configured (or active responsive) line-wrapping mode of a
 * flex container.
 * @param flex The flex container to query.
 * @param out_wrap Output pointer receiving the wrap mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_get_wrap(const cmn_flex_t *flex,
                              cmn_flex_wrap_e *out_wrap) {
  cmn_error_e rc;
  if (out_wrap == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_wrap = flex->active_wrap;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the main-axis justification mode of a flex container.
 * @param flex The flex container to modify.
 * @param justify The desired `cmn_justify_content_e`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_set_justify_content(cmn_flex_t *flex,
                                         cmn_justify_content_e justify) {
  cmn_error_e rc;
  if ((unsigned int)justify > (unsigned int)CMN_JUSTIFY_SPACE_EVENLY) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->justify = justify;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the main-axis justification mode of a flex container.
 * @param flex The flex container to query.
 * @param out_justify Output pointer receiving the justification mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_get_justify_content(const cmn_flex_t *flex,
                                         cmn_justify_content_e *out_justify) {
  cmn_error_e rc;
  if (out_justify == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_justify = flex->justify;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the default cross-axis alignment for items in a flex container.
 * @param flex The flex container to modify.
 * @param align The desired `cmn_align_items_e`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_set_align_items(cmn_flex_t *flex,
                                     cmn_align_items_e align) {
  cmn_error_e rc;
  if (align < CMN_ALIGN_STRETCH || align > CMN_ALIGN_CENTER) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->align_items = align;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the default cross-axis alignment for items in a flex container.
 * @param flex The flex container to query.
 * @param out_align Output pointer receiving the alignment mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_get_align_items(const cmn_flex_t *flex,
                                     cmn_align_items_e *out_align) {
  cmn_error_e rc;
  if (out_align == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_align = flex->align_items;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the row and column gaps (in pixels) between items in a flex
 * container.
 * @param flex The flex container to modify.
 * @param row_gap Vertical gap between lines/items (`>= 0`).
 * @param column_gap Horizontal gap between lines/items (`>= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_set_gap(cmn_flex_t *flex, int row_gap, int column_gap) {
  cmn_error_e rc;
  if (row_gap < 0 || column_gap < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->row_gap = row_gap;
  flex->column_gap = column_gap;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the row and column gaps of a flex container.
 * @param flex The flex container to query.
 * @param out_row_gap Output pointer receiving the row gap.
 * @param out_column_gap Output pointer receiving the column gap.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_get_gap(const cmn_flex_t *flex, int *out_row_gap,
                             int *out_column_gap) {
  cmn_error_e rc;
  if (out_row_gap == NULL || out_column_gap == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_row_gap = flex->row_gap;
  *out_column_gap = flex->column_gap;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the inner padding insets of a flex container.
 * @param flex The flex container to modify.
 * @param padding Padding insets (`top`, `right`, `bottom`, `left` >= 0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_set_padding(cmn_flex_t *flex, cmn_edges_t padding) {
  cmn_error_e rc;
  if (padding.top < 0 || padding.right < 0 || padding.bottom < 0 ||
      padding.left < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  flex->padding = padding;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the inner padding insets of a flex container.
 * @param flex The flex container to query.
 * @param out_padding Output pointer receiving the padding insets.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_get_padding(const cmn_flex_t *flex,
                                 cmn_edges_t *out_padding) {
  cmn_error_e rc;
  if (out_padding == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_padding = flex->padding;
  return CMN_SUCCESS;
}

/**
 * @brief Validates a `cmn_flex_item_style_t` structure.
 * @param style Pointer to style to validate.
 * @return CMN_SUCCESS if valid, CMN_ERR_INVAL otherwise.
 */
static cmn_error_e
validate_flex_item_style(const cmn_flex_item_style_t *style) {
  if (style->flex_grow < 0.0f || style->flex_shrink < 0.0f ||
      style->min_width < 0 || style->min_height < 0 ||
      (unsigned int)style->align_self > (unsigned int)CMN_ALIGN_CENTER ||
      style->margin.top < 0 || style->margin.right < 0 ||
      style->margin.bottom < 0 || style->margin.left < 0) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Adds a child widget to a flex container with optional flex item
 * styling and binds its native parent.
 * @param flex The parent flex container.
 * @param child The child widget (`cmn_button_t *`, `cmn_flex_t *`, etc.).
 * @param style Optional pointer to item style (if NULL, default style is used).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_add_child(cmn_flex_t *flex, void *child,
                               const cmn_flex_item_style_t *style) {
  cmn_flex_item_style_t resolved_style;
  cmn_error_e rc;

  if (child == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (style != NULL) {
    rc = validate_flex_item_style(style);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    resolved_style = *style;
  } else {
    memset(&resolved_style, 0, sizeof(resolved_style));
    resolved_style.flex_shrink = 1.0f;
    resolved_style.align_self = CMN_ALIGN_AUTO;
  }

  if (flex->child_count >= CMN_LAYOUT_MAX_CHILDREN) {
    return CMN_ERR_NOMEM;
  }

  rc = cmn_widget_set_parent(flex, child);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  flex->children[flex->child_count].widget = child;
  flex->children[flex->child_count].style = resolved_style;
  flex->children[flex->child_count].intrinsic_rect =
      ((const cmn_widget_header_t *)child)->bounds;
  flex->children[flex->child_count].computed_rect =
      flex->children[flex->child_count].intrinsic_rect;
  flex->child_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Updates the flex item style of an existing child widget in a flex
 * container.
 * @param flex The flex container.
 * @param child The child widget already added to `flex`.
 * @param style New flex item style to apply.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if `child` is not in
 * `flex`, or CMN_ERR_INVAL on invalid arguments.
 */
cmn_error_e cmn_flex_set_child_style(cmn_flex_t *flex, const void *child,
                                     const cmn_flex_item_style_t *style) {
  size_t i;
  cmn_error_e rc;
  if (child == NULL || style == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = validate_flex_item_style(style);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0; i < flex->child_count; ++i) {
    if (flex->children[i].widget == child) {
      flex->children[i].style = *style;
      return CMN_SUCCESS;
    }
  }
  return CMN_ERR_NOT_FOUND;
}

/**
 * @brief Retrieves the computed bounding rectangle of a child widget inside a
 * flex container.
 * @param flex The flex container.
 * @param child The child widget to query.
 * @param out_rect Output pointer receiving the computed `cmn_rect_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if `child` is not in
 * `flex`, or CMN_ERR_INVAL on NULL arguments.
 */
cmn_error_e cmn_flex_get_child_rect(const cmn_flex_t *flex, const void *child,
                                    cmn_rect_t *out_rect) {
  size_t i;
  cmn_error_e rc;
  if (child == NULL || out_rect == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0; i < flex->child_count; ++i) {
    if (flex->children[i].widget == child) {
      *out_rect = flex->children[i].computed_rect;
      return CMN_SUCCESS;
    }
  }
  return CMN_ERR_NOT_FOUND;
}

/**
 * @brief Registers a responsive breakpoint rule on a flex container so that
 * when `available_width <= max_width`, the container automatically switches to
 * the specified `direction` and `wrap` mode (e.g., row -> column on narrow
 * windows).
 * @param flex The flex container to configure.
 * @param max_width Maximum container width in pixels for this breakpoint (`>
 * 0`).
 * @param direction Flex direction to activate when width `<= max_width`.
 * @param wrap Flex wrap mode to activate when width `<= max_width`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_add_breakpoint(cmn_flex_t *flex, int max_width,
                                    cmn_flex_direction_e direction,
                                    cmn_flex_wrap_e wrap) {
  cmn_error_e rc;
  if (max_width <= 0 ||
      (unsigned int)direction > (unsigned int)CMN_FLEX_COLUMN_REVERSE ||
      (unsigned int)wrap > (unsigned int)CMN_FLEX_WRAP_REVERSE) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (flex->breakpoint_count >= CMN_LAYOUT_MAX_BREAKPOINTS) {
    return CMN_ERR_NOMEM;
  }
  flex->breakpoints[flex->breakpoint_count].max_width = max_width;
  flex->breakpoints[flex->breakpoint_count].dir = direction;
  flex->breakpoints[flex->breakpoint_count].wrap = wrap;
  flex->breakpoint_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Internal structure representing a single line of flex items during
 * `cmn_flex_compute_layout`.
 */
struct cmn_flex_line_s {
  size_t start_idx; /**< Index of first child in this line. */
  size_t count;     /**< Number of children in this line. */
  int cross_size;   /**< Computed cross-axis size of this line. */
};

/**
 * @brief Computes the responsive Flexbox layout for the given available width
 * and height, updating all child rectangles, nested layout containers, and
 * native widget bounds.
 * @param flex The flex container to layout.
 * @param available_width Available width in pixels (`>= 0`).
 * @param available_height Available height in pixels (`>= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_flex_compute_layout(cmn_flex_t *flex, int available_width,
                                    int available_height) {
  cmn_flex_direction_e dir;
  cmn_flex_wrap_e wrap;
  int best_bp_width = 0;
  int is_row;
  int is_rev;
  int main_avail;
  int cross_avail;
  int main_gap;
  int cross_gap;
  struct cmn_flex_line_s lines[CMN_LAYOUT_MAX_CHILDREN];
  size_t line_count = 0;
  int item_main[CMN_LAYOUT_MAX_CHILDREN];
  int item_cross[CMN_LAYOUT_MAX_CHILDREN];
  size_t i;
  size_t l;
  int cross_cursor;
  int total_lines_cross = 0;
  cmn_error_e rc;

  if (available_width < 0 || available_height < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(flex, CMN_WIDGET_KIND_FLEX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  flex->base.bounds.width = available_width;
  flex->base.bounds.height = available_height;

  /* 1. Evaluate responsive breakpoints (pick smallest matching max_width) */
  dir = flex->direction;
  wrap = flex->wrap;
  for (i = 0; i < flex->breakpoint_count; ++i) {
    if (available_width <= flex->breakpoints[i].max_width) {
      if (best_bp_width == 0 ||
          flex->breakpoints[i].max_width < best_bp_width) {
        best_bp_width = flex->breakpoints[i].max_width;
        dir = flex->breakpoints[i].dir;
        wrap = flex->breakpoints[i].wrap;
      }
    }
  }
  flex->active_dir = dir;
  flex->active_wrap = wrap;

  if (flex->child_count == 0) {
    return CMN_SUCCESS;
  }

  is_row = (dir == CMN_FLEX_ROW || dir == CMN_FLEX_ROW_REVERSE) ? 1 : 0;
  is_rev =
      (dir == CMN_FLEX_ROW_REVERSE || dir == CMN_FLEX_COLUMN_REVERSE) ? 1 : 0;

  main_avail =
      is_row ? (available_width - flex->padding.left - flex->padding.right)
             : (available_height - flex->padding.top - flex->padding.bottom);
  cross_avail =
      is_row ? (available_height - flex->padding.top - flex->padding.bottom)
             : (available_width - flex->padding.left - flex->padding.right);
  if (main_avail < 0) {
    main_avail = 0;
  }
  if (cross_avail < 0) {
    cross_avail = 0;
  }

  main_gap = is_row ? flex->column_gap : flex->row_gap;
  cross_gap = is_row ? flex->row_gap : flex->column_gap;

  /* 2. Determine initial main/cross sizes of each child */
  for (i = 0; i < flex->child_count; ++i) {
    const cmn_rect_t *intr = &flex->children[i].intrinsic_rect;
    const cmn_flex_item_style_t *st = &flex->children[i].style;
    int intrinsic_main = is_row ? intr->width : intr->height;
    int intrinsic_cross = is_row ? intr->height : intr->width;
    int base_m = (st->flex_basis > 0) ? st->flex_basis : intrinsic_main;

    item_main[i] = cmn_layout_calc_clamp_dimension(
        base_m, is_row ? st->min_width : st->min_height,
        is_row ? st->max_width : st->max_height);
    item_cross[i] = cmn_layout_calc_clamp_dimension(
        intrinsic_cross, is_row ? st->min_height : st->min_width,
        is_row ? st->max_height : st->max_width);
  }

  /* 3. Partition items into flex lines */
  {
    size_t line_start = 0;
    int accum_main = 0;
    for (i = 0; i < flex->child_count; ++i) {
      const cmn_flex_item_style_t *st = &flex->children[i].style;
      int margin_main = is_row ? (st->margin.left + st->margin.right)
                               : (st->margin.top + st->margin.bottom);
      int outer_main = item_main[i] + margin_main;
      int gap_add = (i > line_start) ? main_gap : 0;

      if (wrap != CMN_FLEX_NOWRAP && i > line_start &&
          (accum_main + gap_add + outer_main) > main_avail) {
        lines[line_count].start_idx = line_start;
        lines[line_count].count = i - line_start;
        lines[line_count].cross_size = 0;
        line_count++;
        line_start = i;
        accum_main = outer_main;
      } else {
        accum_main += gap_add + outer_main;
      }
    }
    lines[line_count].start_idx = line_start;
    lines[line_count].count = flex->child_count - line_start;
    lines[line_count].cross_size = 0;
    line_count++;
  }

  /* 4. Resolve flexible lengths (grow / shrink) and line cross sizes */
  for (l = 0; l < line_count; ++l) {
    size_t s = lines[l].start_idx;
    size_t c = lines[l].count;
    int used_main = 0;
    float total_grow = 0.0f;
    float total_shrink = 0.0f;
    int max_cross = 0;
    int free_space;

    for (i = s; i < s + c; ++i) {
      const cmn_flex_item_style_t *st = &flex->children[i].style;
      int margin_main = is_row ? (st->margin.left + st->margin.right)
                               : (st->margin.top + st->margin.bottom);
      used_main += item_main[i] + margin_main;
      if (i > s) {
        used_main += main_gap;
      }
      total_grow += st->flex_grow;
      total_shrink += st->flex_shrink;
    }

    free_space = main_avail - used_main;
    if (free_space > 0 && total_grow > 0.0f) {
      int distributed = 0;
      size_t last_grow_idx = s;
      for (i = s; i < s + c; ++i) {
        if (flex->children[i].style.flex_grow > 0.0f) {
          last_grow_idx = i;
        }
      }
      for (i = s; i < s + c; ++i) {
        const cmn_flex_item_style_t *st = &flex->children[i].style;
        if (st->flex_grow > 0.0f) {
          int share =
              (i == last_grow_idx)
                  ? (free_space - distributed)
                  : (int)(((float)free_space * st->flex_grow) / total_grow);
          distributed += share;
          item_main[i] = cmn_layout_calc_clamp_dimension(
              item_main[i] + share, is_row ? st->min_width : st->min_height,
              is_row ? st->max_width : st->max_height);
        }
      }
    } else if (free_space < 0 && total_shrink > 0.0f) {
      int deficit = -free_space;
      int shrunk = 0;
      size_t last_shrink_idx = s;
      for (i = s; i < s + c; ++i) {
        if (flex->children[i].style.flex_shrink > 0.0f) {
          last_shrink_idx = i;
        }
      }
      for (i = s; i < s + c; ++i) {
        const cmn_flex_item_style_t *st = &flex->children[i].style;
        if (st->flex_shrink > 0.0f) {
          int share =
              (i == last_shrink_idx)
                  ? (deficit - shrunk)
                  : (int)(((float)deficit * st->flex_shrink) / total_shrink);
          shrunk += share;
          item_main[i] = cmn_layout_calc_clamp_dimension(
              item_main[i] - share, is_row ? st->min_width : st->min_height,
              is_row ? st->max_width : st->max_height);
        }
      }
    }

    for (i = s; i < s + c; ++i) {
      const cmn_flex_item_style_t *st = &flex->children[i].style;
      int margin_cross = is_row ? (st->margin.top + st->margin.bottom)
                                : (st->margin.left + st->margin.right);
      int outer_cross = item_cross[i] + margin_cross;
      if (outer_cross > max_cross) {
        max_cross = outer_cross;
      }
    }

    if (line_count == 1 && cross_avail > 0) {
      lines[l].cross_size = cross_avail;
    } else {
      lines[l].cross_size = max_cross;
    }
    total_lines_cross += lines[l].cross_size;
    if (l > 0) {
      total_lines_cross += cross_gap;
    }
  }

  /* 5. Position items along main and cross axes */
  cross_cursor = is_row ? flex->padding.top : flex->padding.left;
  if (wrap == CMN_FLEX_WRAP_REVERSE && cross_avail > total_lines_cross) {
    cross_cursor += (cross_avail - total_lines_cross);
  }

  for (l = 0; l < line_count; ++l) {
    size_t line_idx =
        (wrap == CMN_FLEX_WRAP_REVERSE) ? (line_count - 1u - l) : l;
    size_t s = lines[line_idx].start_idx;
    size_t c = lines[line_idx].count;
    int line_cross = lines[line_idx].cross_size;
    int used_main = 0;
    int rem_main;
    int main_start_offset = 0;
    int extra_gap = 0;
    int main_cursor;
    size_t k;

    for (i = s; i < s + c; ++i) {
      const cmn_flex_item_style_t *st = &flex->children[i].style;
      int margin_main = is_row ? (st->margin.left + st->margin.right)
                               : (st->margin.top + st->margin.bottom);
      used_main += item_main[i] + margin_main;
      if (i > s) {
        used_main += main_gap;
      }
    }

    rem_main = main_avail - used_main;
    if (rem_main < 0) {
      rem_main = 0;
    }

    switch (flex->justify) {
    case CMN_JUSTIFY_FLEX_END:
      main_start_offset = rem_main;
      break;
    case CMN_JUSTIFY_CENTER:
      main_start_offset = rem_main / 2;
      break;
    case CMN_JUSTIFY_SPACE_BETWEEN:
      if (c > 1) {
        extra_gap = rem_main / (int)(c - 1);
      }
      break;
    case CMN_JUSTIFY_SPACE_AROUND:
      extra_gap = rem_main / (int)c;
      main_start_offset = extra_gap / 2;
      break;
    case CMN_JUSTIFY_SPACE_EVENLY:
      extra_gap = rem_main / (int)(c + 1);
      main_start_offset = extra_gap;
      break;
    default:
      main_start_offset = 0;
      break;
    }

    main_cursor =
        (is_row ? flex->padding.left : flex->padding.top) + main_start_offset;

    for (k = 0; k < c; ++k) {
      size_t idx = is_rev ? (s + c - 1u - k) : (s + k);
      const cmn_flex_item_style_t *st = &flex->children[idx].style;
      cmn_align_items_e align = (st->align_self != CMN_ALIGN_AUTO)
                                    ? st->align_self
                                    : flex->align_items;
      int m_lead = is_row ? st->margin.left : st->margin.top;
      int m_trail = is_row ? st->margin.right : st->margin.bottom;
      int c_lead = is_row ? st->margin.top : st->margin.left;
      int c_trail = is_row ? st->margin.bottom : st->margin.right;
      int resolved_cross = item_cross[idx];
      int cross_pos = cross_cursor + c_lead;
      int avail_item_cross = line_cross - c_lead - c_trail;
      cmn_rect_t rect;

      if (avail_item_cross < 0) {
        avail_item_cross = 0;
      }

      if (align == CMN_ALIGN_STRETCH) {
        resolved_cross = cmn_layout_calc_clamp_dimension(
            avail_item_cross, is_row ? st->min_height : st->min_width,
            is_row ? st->max_height : st->max_width);
      } else if (align == CMN_ALIGN_FLEX_END) {
        cross_pos = cross_cursor + line_cross - c_trail - resolved_cross;
      } else if (align == CMN_ALIGN_CENTER) {
        cross_pos =
            cross_cursor + c_lead + (avail_item_cross - resolved_cross) / 2;
      }

      if (is_row) {
        rect.x = main_cursor + m_lead;
        rect.y = cross_pos;
        rect.width = item_main[idx];
        rect.height = resolved_cross;
      } else {
        rect.x = cross_pos;
        rect.y = main_cursor + m_lead;
        rect.width = resolved_cross;
        rect.height = item_main[idx];
      }

      if (flex->is_rtl != CMN_FALSE) {
        rect.x = available_width - rect.x - rect.width;
      }

      flex->children[idx].computed_rect = rect;
      rc = cmn_layout_apply_child(flex->children[idx].widget, rect);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      main_cursor += m_lead + item_main[idx] + m_trail + main_gap + extra_gap;
    }

    cross_cursor += line_cross + cross_gap;
  }

  return CMN_SUCCESS;
}
