#ifndef CMN_WIDGET_H
#define CMN_WIDGET_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
#include "cmn/layout.h"
#include "cmn/widget_window.h"
#include "cmn/widget_controls.h"
#include "cmn/widget_selection.h"
#include "cmn/widget_views.h"
#include "cmn/widget_containers.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget.h
 * @brief Core UI widgets, containers, menus, and windowing umbrella header.
 */

/**
 * @defgroup cmn_widget Widgets and Windowing
 * @brief Widgets and Windowing module.
 * @{
 */

/* --- Type-Safe Upcasts & Polymorphic Widget API --- */

/**
 * @brief Upcasts a `cmn_window_t` to a `cmn_container_t`.
 * @param window The window instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e
cmn_window_as_container(cmn_window_t *window, cmn_container_t **out_container);

/**
 * @brief Upcasts a `cmn_vbox_t` to a `cmn_container_t`.
 * @param vbox The vertical box instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e
cmn_vbox_as_container(cmn_vbox_t *vbox, cmn_container_t **out_container);

/**
 * @brief Upcasts a `cmn_hbox_t` to a `cmn_container_t`.
 * @param hbox The horizontal box instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e
cmn_hbox_as_container(cmn_hbox_t *hbox, cmn_container_t **out_container);

/**
 * @brief Upcasts a `cmn_vbox_t` to a `cmn_widget_t`.
 * @param vbox The vertical box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_vbox_as_widget(cmn_vbox_t *vbox,
                                              cmn_widget_t **out_widget);

/**
 * @brief Upcasts a `cmn_hbox_t` to a `cmn_widget_t`.
 * @param hbox The horizontal box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_hbox_as_widget(cmn_hbox_t *hbox,
                                              cmn_widget_t **out_widget);

/**
 * @brief Upcasts a `cmn_button_t` to a `cmn_widget_t`.
 * @param button The button instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_as_widget(cmn_button_t *button,
                                                cmn_widget_t **out_widget);

/**
 * @brief Upcasts a `cmn_label_t` to a `cmn_widget_t`.
 * @param label The label instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_as_widget(cmn_label_t *label,
                                               cmn_widget_t **out_widget);

/**
 * @brief Upcasts a `cmn_textbox_t` to a `cmn_widget_t`.
 * @param textbox The textbox instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_as_widget(cmn_textbox_t *textbox,
                                                 cmn_widget_t **out_widget);

/**
 * @brief Upcasts a `cmn_textview_t` to a `cmn_widget_t`.
 * @param textview The textview instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_as_widget(cmn_textview_t *textview,
                                                  cmn_widget_t **out_widget);

/**
 * @brief Polymorphically destroys any widget handle created by cmn.
 * @param widget Pointer to the widget pointer to destroy and set to NULL.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_destroy(cmn_widget_t **widget);

/**
 * @brief Sets the parent container of a child widget using validated handles.
 * @param parent The parent container or window (`cmn_container_t *`,
 * `cmn_window_t *`, `cmn_vbox_t *`, or `cmn_hbox_t *`).
 * @param child The child widget (`cmn_widget_t *` or any concrete widget).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_set_parent(void *parent, void *child);

/* --- Cell-Level Widget Controls --- */

/**
 * @brief Sets whether any widget is interactive/enabled.
 * @param widget The widget to modify.
 * @param enabled `CMN_TRUE` to enable, `CMN_FALSE` to disable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_set_enabled(void *widget,
                                                  cmn_bool_t enabled);

/**
 * @brief Queries whether any widget is interactive/enabled.
 * @param widget The widget to query.
 * @param out_enabled Pointer receiving `CMN_TRUE` if enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_get_enabled(const void *widget,
                                                  cmn_bool_t *out_enabled);

/**
 * @brief Sets whether any widget is visible in its layout cell.
 * @param widget The widget to modify.
 * @param visible `CMN_TRUE` to show, `CMN_FALSE` to hide.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_set_visible(void *widget,
                                                  cmn_bool_t visible);

/**
 * @brief Queries whether any widget is visible in its layout cell.
 * @param widget The widget to query.
 * @param out_visible Pointer receiving `CMN_TRUE` if visible.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_get_visible(const void *widget,
                                                  cmn_bool_t *out_visible);

/**
 * @brief Sets the cell padding edges around any widget.
 * @param widget The widget to modify.
 * @param padding Padding edges (`top >= 0`, `right >= 0`, `bottom >= 0`,
 * `left >= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_set_padding(void *widget,
                                                  cmn_edges_t padding);

/**
 * @brief Gets the cell padding edges around any widget.
 * @param widget The widget to query.
 * @param out_padding Pointer receiving the `cmn_edges_t` padding.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_get_padding(const void *widget,
                                                  cmn_edges_t *out_padding);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_H */
