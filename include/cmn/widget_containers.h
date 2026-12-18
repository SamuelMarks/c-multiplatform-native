#ifndef CMN_WIDGET_CONTAINERS_H
#define CMN_WIDGET_CONTAINERS_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget_containers.h
 * @brief Box containers, grouping/scrollable panels, tabbed containers, and
 * split views.
 */

/**
 * @ingroup cmn_widget
 * @{
 */

/* --- Layout Containers --- */

/**
 * @brief Creates a vertical box layout container.
 * @param out_vbox Pointer to store the created vertical box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_vbox_create(cmn_vbox_t **out_vbox);

/**
 * @brief Destroys a vertical box layout container.
 * @param vbox Pointer to the vertical box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_vbox_destroy(cmn_vbox_t **vbox);

/**
 * @brief Creates a horizontal box layout container.
 * @param out_hbox Pointer to store the created horizontal box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_hbox_create(cmn_hbox_t **out_hbox);

/**
 * @brief Destroys a horizontal box layout container.
 * @param hbox Pointer to the horizontal box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_hbox_destroy(cmn_hbox_t **hbox);

/* --- Panel Container --- */

/**
 * @brief Creates a new grouping panel container.
 * @param out_panel Pointer to store the created panel.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_panel_create(cmn_panel_t **out_panel);

/**
 * @brief Creates a new scrollable panel container.
 * @param out_panel Pointer to store the created scrollable panel.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_panel_create_scroll(cmn_panel_t **out_panel);

/**
 * @brief Queries whether a panel container has scrollbars enabled.
 * @param panel The panel to query.
 * @param out_scrollable Pointer receiving `CMN_TRUE` if scrollable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_panel_is_scrollable(const cmn_panel_t *panel,
                                                   cmn_bool_t *out_scrollable);

/**
 * @brief Upcasts a `cmn_panel_t` to a `cmn_container_t`.
 * @param panel The panel instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_panel_as_container(cmn_panel_t *panel, cmn_container_t **out_container);

/**
 * @brief Upcasts a `cmn_panel_t` to a `cmn_widget_t`.
 * @param panel The panel instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_panel_as_widget(cmn_panel_t *panel,
                                               cmn_widget_t **out_widget);

/**
 * @brief Destroys a panel container and frees its memory.
 * @param panel Pointer to the panel pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_panel_destroy(cmn_panel_t **panel);

/* --- Tabs Container --- */

/**
 * @brief Callback function signature for tab selection events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_tabs_select_fn)(void *userdata);

/**
 * @brief Creates a new tabbed container widget.
 * @param out_tabs Pointer to store the created tabs widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_create(cmn_tabs_t **out_tabs);

/**
 * @brief Appends a tab page with a title and child content widget.
 * @param tabs The tabs container to modify.
 * @param title Title label of the tab page.
 * @param content Child widget or container for the tab page (may be NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_add_tab(cmn_tabs_t *tabs, const char *title,
                                            void *content);

/**
 * @brief Gets the number of tabs in a tabbed container.
 * @param tabs The tabs container to query.
 * @param out_count Pointer to store the tab count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_get_count(const cmn_tabs_t *tabs,
                                              uint32_t *out_count);

/**
 * @brief Gets the title of a tab page by index.
 * @param tabs The tabs container to query.
 * @param index Zero-based tab index.
 * @param out_title Pointer to store the tab title string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_get_tab_title(const cmn_tabs_t *tabs,
                                                  uint32_t index,
                                                  const char **out_title);

/**
 * @brief Gets the content widget associated with a tab page.
 * @param tabs The tabs container to query.
 * @param index Zero-based tab index.
 * @param out_content Pointer to store the content widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_get_tab_content(const cmn_tabs_t *tabs,
                                                    uint32_t index,
                                                    void **out_content);

/**
 * @brief Selects the active tab page by index.
 * @param tabs The tabs container to modify.
 * @param index Zero-based tab index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_set_selected(cmn_tabs_t *tabs,
                                                 uint32_t index);

/**
 * @brief Gets the active tab page index.
 * @param tabs The tabs container to query.
 * @param out_index Pointer to store the active tab index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_get_selected(const cmn_tabs_t *tabs,
                                                 uint32_t *out_index);

/**
 * @brief Sets the tab selection callback.
 * @param tabs The tabs container to modify.
 * @param cb Callback function invoked when active tab changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_set_on_select(cmn_tabs_t *tabs,
                                                  cmn_tabs_select_fn cb,
                                                  void *userdata);

/**
 * @brief Programmatically triggers the tab selection callback.
 * @param tabs The tabs container to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_trigger_select(cmn_tabs_t *tabs);

/**
 * @brief Upcasts a `cmn_tabs_t` to a `cmn_widget_t`.
 * @param tabs The tabs container instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_as_widget(cmn_tabs_t *tabs,
                                              cmn_widget_t **out_widget);

/**
 * @brief Destroys a tabs container and frees its memory.
 * @param tabs Pointer to the tabs pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tabs_destroy(cmn_tabs_t **tabs);

/* --- SplitView Container --- */

/**
 * @brief Creates a horizontal split view with a horizontal divider.
 * @param out_splitview Pointer to store the created split view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_splitview_create_horizontal(cmn_splitview_t **out_splitview);

/**
 * @brief Creates a vertical split view with a vertical divider.
 * @param out_splitview Pointer to store the created split view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_splitview_create_vertical(cmn_splitview_t **out_splitview);

/**
 * @brief Queries whether a split view uses a vertical divider.
 * @param splitview The split view to query.
 * @param out_vertical Pointer receiving `CMN_TRUE` if vertical.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_is_vertical(
    const cmn_splitview_t *splitview, cmn_bool_t *out_vertical);

/**
 * @brief Attaches the two child panes of a split view.
 * @param splitview The split view to modify.
 * @param child0 First pane child widget.
 * @param child1 Second pane child widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_set_children(
    cmn_splitview_t *splitview, void *child0, void *child1);

/**
 * @brief Gets the two child panes of a split view.
 * @param splitview The split view to query.
 * @param out_child0 Pointer to store the first pane widget.
 * @param out_child1 Pointer to store the second pane widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_get_children(
    const cmn_splitview_t *splitview, void **out_child0, void **out_child1);

/**
 * @brief Sets the normalized divider position (`[0.0, 1.0]`) of a split view.
 * @param splitview The split view to modify.
 * @param pos Normalized divider ratio in `[0.0, 1.0]`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_set_pos(cmn_splitview_t *splitview,
                                                 double pos);

/**
 * @brief Gets the normalized divider position (`[0.0, 1.0]`) of a split view.
 * @param splitview The split view to query.
 * @param out_pos Pointer to store the divider ratio.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_splitview_get_pos(const cmn_splitview_t *splitview, double *out_pos);

/**
 * @brief Sets the visibility of pane `0` or pane `1`.
 * @param splitview The split view to modify.
 * @param pane_index Pane index (`0` or `1`).
 * @param visible `CMN_TRUE` if visible, `CMN_FALSE` if collapsed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_set_pane_visible(
    cmn_splitview_t *splitview, int pane_index, cmn_bool_t visible);

/**
 * @brief Gets the visibility of pane `0` or pane `1`.
 * @param splitview The split view to query.
 * @param pane_index Pane index (`0` or `1`).
 * @param out_visible Pointer receiving `CMN_TRUE` if visible.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_get_pane_visible(
    const cmn_splitview_t *splitview, int pane_index, cmn_bool_t *out_visible);

/**
 * @brief Upcasts a `cmn_splitview_t` to a `cmn_widget_t`.
 * @param splitview The split view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_as_widget(cmn_splitview_t *splitview,
                                                   cmn_widget_t **out_widget);

/**
 * @brief Destroys a split view and frees its memory.
 * @param splitview Pointer to the split view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_splitview_destroy(cmn_splitview_t **splitview);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_CONTAINERS_H */
