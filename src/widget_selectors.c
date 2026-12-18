/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "widget_internal.h"
#include "cmn/widget.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
/* clang-format on */

/**
 * @file widget_selectors.c
 * @brief Cross-platform item selector, grouping container, and color picker
 * implementations (popup, combo, listbox, panel, tabs, splitview, colorpicker).
 */

/* --- PopUp --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_popup_t`.
 * @param ptr Address of the pop-up pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_popup_adapter(void **ptr) {
  return cmn_popup_destroy((cmn_popup_t **)ptr);
}

/**
 * @brief Creates a new drop-down pop-up selector widget.
 * @param out_popup Pointer to store the created pop-up widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_create(cmn_popup_t **out_popup) {
  return cmn_widget_alloc_and_init(sizeof(cmn_popup_t), CMN_WIDGET_KIND_POPUP,
                                   destroy_popup_adapter, (void **)out_popup);
}

/**
 * @brief Appends an option item to a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param text The item text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_add_item(cmn_popup_t *popup, const char *text) {
  uint32_t slot;
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  if (popup->count >= CMN_WIDGET_MAX_ITEMS) {
    return CMN_ERR_NOMEM;
  }
  slot = popup->count;
  rc = cmn_strcpy_s(popup->items[slot], sizeof(popup->items[slot]), text);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  popup->count++;
  return cmn_backend_widget_sync(&popup->base);
}

/**
 * @brief Replaces the text of an existing item in a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param index Zero-based item index.
 * @param text Replacement UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_set_item(cmn_popup_t *popup, uint32_t index,
                               const char *text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL || index >= popup->count) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(popup->items[index], sizeof(popup->items[index]), text),
      &popup->base);
}

/**
 * @brief Removes all items from a pop-up selector.
 * @param popup The pop-up widget to clear.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_clear(cmn_popup_t *popup) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  popup->count = 0;
  popup->selected = 0;
  return cmn_backend_widget_sync(&popup->base);
}

/**
 * @brief Gets the number of items in a pop-up selector.
 * @param popup The pop-up widget to query.
 * @param out_count Pointer to store the item count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_get_count(const cmn_popup_t *popup, uint32_t *out_count) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_count = popup->count;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the selected item index of a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param index Zero-based index of the item to select.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_set_selected(cmn_popup_t *popup, uint32_t index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index >= popup->count) {
    return CMN_ERR_INVAL;
  }
  popup->selected = index;
  return cmn_backend_widget_sync(&popup->base);
}

/**
 * @brief Gets the selected item index of a pop-up selector.
 * @param popup The pop-up widget to query.
 * @param out_index Pointer to store the selected item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_get_selected(const cmn_popup_t *popup,
                                   uint32_t *out_index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_index == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_index = popup->selected;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the text of an item in a pop-up selector.
 * @param popup The pop-up widget to query.
 * @param index Zero-based item index.
 * @param out_text Pointer to store the item text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_get_item_text(const cmn_popup_t *popup, uint32_t index,
                                    const char **out_text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL || index >= popup->count) {
    return CMN_ERR_INVAL;
  }
  *out_text = popup->items[index];
  return CMN_SUCCESS;
}

/**
 * @brief Sets the selection callback for a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param cb Callback function invoked on item selection.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_set_on_select(cmn_popup_t *popup, cmn_popup_select_fn cb,
                                    void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  popup->on_select = cb;
  popup->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the selection callback of a pop-up selector.
 * @param popup The pop-up widget to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_trigger_select(cmn_popup_t *popup) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(popup, CMN_WIDGET_KIND_POPUP);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (popup->on_select != NULL) {
    return popup->on_select(popup->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_popup_t` to a `cmn_widget_t`.
 * @param popup The pop-up instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_as_widget(cmn_popup_t *popup, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(popup, CMN_WIDGET_KIND_POPUP,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a pop-up selector and frees its memory.
 * @param popup Pointer to the pop-up pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_popup_destroy(cmn_popup_t **popup) {
  return cmn_widget_destroy_extended((void **)popup, CMN_WIDGET_KIND_POPUP);
}

/* --- Combo --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_combo_t`.
 * @param ptr Address of the combo box pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_combo_adapter(void **ptr) {
  return cmn_combo_destroy((cmn_combo_t **)ptr);
}

/**
 * @brief Creates a new editable combo box widget.
 * @param out_combo Pointer to store the created combo box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_create(cmn_combo_t **out_combo) {
  return cmn_widget_alloc_and_init(sizeof(cmn_combo_t), CMN_WIDGET_KIND_COMBO,
                                   destroy_combo_adapter, (void **)out_combo);
}

/**
 * @brief Sets the editable text of a combo box.
 * @param combo The combo box to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_set_text(cmn_combo_t *combo, const char *text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(combo->text, sizeof(combo->text), text), &combo->base);
}

/**
 * @brief Gets the current editable text of a combo box.
 * @param combo The combo box to query.
 * @param out_text Pointer to store the current UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_get_text(const cmn_combo_t *combo,
                               const char **out_text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_text = combo->text;
  return CMN_SUCCESS;
}

/**
 * @brief Appends a suggestion item to a combo box.
 * @param combo The combo box to modify.
 * @param text The item text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_add_item(cmn_combo_t *combo, const char *text) {
  uint32_t slot;
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  if (combo->count >= CMN_WIDGET_MAX_ITEMS) {
    return CMN_ERR_NOMEM;
  }
  slot = combo->count;
  rc = cmn_strcpy_s(combo->items[slot], sizeof(combo->items[slot]), text);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  combo->count++;
  return cmn_backend_widget_sync(&combo->base);
}

/**
 * @brief Removes all suggestion items from a combo box.
 * @param combo The combo box to clear.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_clear(cmn_combo_t *combo) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  combo->count = 0;
  combo->selected = 0;
  return cmn_backend_widget_sync(&combo->base);
}

/**
 * @brief Gets the number of suggestion items in a combo box.
 * @param combo The combo box to query.
 * @param out_count Pointer to store the item count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_get_count(const cmn_combo_t *combo, uint32_t *out_count) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_count = combo->count;
  return CMN_SUCCESS;
}

/**
 * @brief Selects a suggestion item by index and updates the combo box text.
 * @param combo The combo box to modify.
 * @param index Zero-based item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_set_selected(cmn_combo_t *combo, uint32_t index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index >= combo->count) {
    return CMN_ERR_INVAL;
  }
  combo->selected = index;
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(combo->text, sizeof(combo->text), combo->items[index]),
      &combo->base);
}

/**
 * @brief Gets the currently selected item index of a combo box.
 * @param combo The combo box to query.
 * @param out_index Pointer to store the selected item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_get_selected(const cmn_combo_t *combo,
                                   uint32_t *out_index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_index == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_index = combo->selected;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the change callback for a combo box.
 * @param combo The combo box to modify.
 * @param cb Callback function invoked when text or selection changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_set_on_change(cmn_combo_t *combo, cmn_combo_change_fn cb,
                                    void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  combo->on_change = cb;
  combo->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the change callback of a combo box.
 * @param combo The combo box to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_trigger_change(cmn_combo_t *combo) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(combo, CMN_WIDGET_KIND_COMBO);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (combo->on_change != NULL) {
    return combo->on_change(combo->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_combo_t` to a `cmn_widget_t`.
 * @param combo The combo box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_as_widget(cmn_combo_t *combo, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(combo, CMN_WIDGET_KIND_COMBO,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a combo box and frees its memory.
 * @param combo Pointer to the combo box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_combo_destroy(cmn_combo_t **combo) {
  return cmn_widget_destroy_extended((void **)combo, CMN_WIDGET_KIND_COMBO);
}

/* --- ListBox --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_listbox_t`.
 * @param ptr Address of the list box pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_listbox_adapter(void **ptr) {
  return cmn_listbox_destroy((cmn_listbox_t **)ptr);
}

/**
 * @brief Creates a new scrollable list box widget.
 * @param out_listbox Pointer to store the created list box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_create(cmn_listbox_t **out_listbox) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_listbox_t), CMN_WIDGET_KIND_LISTBOX, destroy_listbox_adapter,
      (void **)out_listbox);
}

/**
 * @brief Appends an item to a list box.
 * @param listbox The list box to modify.
 * @param text The item text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_add_item(cmn_listbox_t *listbox, const char *text) {
  uint32_t slot;
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  if (listbox->count >= CMN_WIDGET_MAX_ITEMS) {
    return CMN_ERR_NOMEM;
  }
  slot = listbox->count;
  rc = cmn_strcpy_s(listbox->items[slot], sizeof(listbox->items[slot]), text);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  listbox->checked[slot] = CMN_FALSE;
  listbox->count++;
  return cmn_backend_widget_sync(&listbox->base);
}

/**
 * @brief Removes an item at `index` from a list box.
 * @param listbox The list box to modify.
 * @param index Zero-based index of the item to remove.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_remove_item(cmn_listbox_t *listbox, uint32_t index) {
  cmn_error_e rc;
  uint32_t i;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index >= listbox->count) {
    return CMN_ERR_INVAL;
  }
  for (i = index; i + 1 < listbox->count; ++i) {
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
    if (memcpy_s(listbox->items[i], sizeof(listbox->items[i]),
                 listbox->items[i + 1], sizeof(listbox->items[i])) != 0) {
      return CMN_ERR_IO;
    }
#else
    memcpy(listbox->items[i], listbox->items[i + 1], sizeof(listbox->items[i]));
#endif
    listbox->checked[i] = listbox->checked[i + 1];
  }
  listbox->count--;
  if (listbox->selected >= listbox->count && listbox->count > 0) {
    listbox->selected = listbox->count - 1;
  }
  return cmn_backend_widget_sync(&listbox->base);
}

/**
 * @brief Clears all items from a list box.
 * @param listbox The list box to clear.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_clear(cmn_listbox_t *listbox) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  listbox->count = 0;
  listbox->selected = 0;
  return cmn_backend_widget_sync(&listbox->base);
}

/**
 * @brief Gets the number of items in a list box.
 * @param listbox The list box to query.
 * @param out_count Pointer to store the item count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_get_count(const cmn_listbox_t *listbox,
                                  uint32_t *out_count) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_count = listbox->count;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the text of an item in a list box.
 * @param listbox The list box to query.
 * @param index Zero-based item index.
 * @param out_text Pointer to store the item text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_get_item_text(const cmn_listbox_t *listbox,
                                      uint32_t index, const char **out_text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL || index >= listbox->count) {
    return CMN_ERR_INVAL;
  }
  *out_text = listbox->items[index];
  return CMN_SUCCESS;
}

/**
 * @brief Selects an item in a list box.
 * @param listbox The list box to modify.
 * @param index Zero-based item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_set_selected(cmn_listbox_t *listbox, uint32_t index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index >= listbox->count) {
    return CMN_ERR_INVAL;
  }
  listbox->selected = index;
  return cmn_backend_widget_sync(&listbox->base);
}

/**
 * @brief Gets the selected item index of a list box.
 * @param listbox The list box to query.
 * @param out_index Pointer to store the selected item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_get_selected(const cmn_listbox_t *listbox,
                                     uint32_t *out_index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_index == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_index = listbox->selected;
  return CMN_SUCCESS;
}

/**
 * @brief Configures whether a list box displays per-row checkboxes.
 * @param listbox The list box to modify.
 * @param checkable `CMN_TRUE` to show checkboxes, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_set_checkable(cmn_listbox_t *listbox,
                                      cmn_bool_t checkable) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((checkable != CMN_FALSE && checkable != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  listbox->checkable = checkable;
  return cmn_backend_widget_sync(&listbox->base);
}

/**
 * @brief Queries whether a list box displays per-row checkboxes.
 * @param listbox The list box to query.
 * @param out_checkable Pointer receiving `CMN_TRUE` if checkable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_get_checkable(const cmn_listbox_t *listbox,
                                      cmn_bool_t *out_checkable) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_checkable == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_checkable = listbox->checkable;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the checked state of a specific item in a list box.
 * @param listbox The list box to modify.
 * @param index Zero-based item index.
 * @param checked `CMN_TRUE` if checked, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_set_checked(cmn_listbox_t *listbox, uint32_t index,
                                    cmn_bool_t checked) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index >= listbox->count ||
      (checked != CMN_FALSE && checked != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  listbox->checked[index] = checked;
  return cmn_backend_widget_sync(&listbox->base);
}

/**
 * @brief Gets the checked state of a specific item in a list box.
 * @param listbox The list box to query.
 * @param index Zero-based item index.
 * @param out_checked Pointer receiving the item's checked state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_get_checked(const cmn_listbox_t *listbox,
                                    uint32_t index, cmn_bool_t *out_checked) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_checked == NULL || index >= listbox->count) {
    return CMN_ERR_INVAL;
  }
  *out_checked = listbox->checked[index];
  return CMN_SUCCESS;
}

/**
 * @brief Sets the selection callback for a list box.
 * @param listbox The list box to modify.
 * @param cb Callback function invoked when selection changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_set_on_select(cmn_listbox_t *listbox,
                                      cmn_listbox_select_fn cb,
                                      void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  listbox->on_select = cb;
  listbox->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the selection callback of a list box.
 * @param listbox The list box to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_trigger_select(cmn_listbox_t *listbox) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(listbox, CMN_WIDGET_KIND_LISTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (listbox->on_select != NULL) {
    return listbox->on_select(listbox->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_listbox_t` to a `cmn_widget_t`.
 * @param listbox The list box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_as_widget(cmn_listbox_t *listbox,
                                  cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(listbox, CMN_WIDGET_KIND_LISTBOX,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a list box and frees its memory.
 * @param listbox Pointer to the list box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_listbox_destroy(cmn_listbox_t **listbox) {
  return cmn_widget_destroy_extended((void **)listbox, CMN_WIDGET_KIND_LISTBOX);
}

/* --- Panel Container --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_panel_t`.
 * @param ptr Address of the panel pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_panel_adapter(void **ptr) {
  return cmn_panel_destroy((cmn_panel_t **)ptr);
}

/**
 * @brief Creates a new grouping panel container.
 * @param out_panel Pointer to store the created panel.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_panel_create(cmn_panel_t **out_panel) {
  return cmn_widget_alloc_and_init(sizeof(cmn_panel_t), CMN_WIDGET_KIND_PANEL,
                                   destroy_panel_adapter, (void **)out_panel);
}

/**
 * @brief Creates a new scrollable panel container.
 * @param out_panel Pointer to store the created scrollable panel.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_panel_create_scroll(cmn_panel_t **out_panel) {
  cmn_error_e rc;
  rc = cmn_panel_create(out_panel);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_panel)->scrollable = CMN_TRUE;
  return cmn_backend_widget_sync(&(*out_panel)->base);
}

/**
 * @brief Queries whether a panel container has scrollbars enabled.
 * @param panel The panel to query.
 * @param out_scrollable Pointer receiving `CMN_TRUE` if scrollable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_panel_is_scrollable(const cmn_panel_t *panel,
                                    cmn_bool_t *out_scrollable) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(panel, CMN_WIDGET_KIND_PANEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_scrollable == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_scrollable = panel->scrollable;
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_panel_t` to a `cmn_container_t`.
 * @param panel The panel instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_panel_as_container(cmn_panel_t *panel,
                                   cmn_container_t **out_container) {
  return cmn_widget_upcast_checked(panel, CMN_WIDGET_KIND_PANEL,
                                   (void **)out_container);
}

/**
 * @brief Upcasts a `cmn_panel_t` to a `cmn_widget_t`.
 * @param panel The panel instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_panel_as_widget(cmn_panel_t *panel, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(panel, CMN_WIDGET_KIND_PANEL,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a panel container and frees its memory.
 * @param panel Pointer to the panel pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_panel_destroy(cmn_panel_t **panel) {
  return cmn_widget_destroy_extended((void **)panel, CMN_WIDGET_KIND_PANEL);
}

/* --- Tabs Container --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_tabs_t`.
 * @param ptr Address of the tabs pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_tabs_adapter(void **ptr) {
  return cmn_tabs_destroy((cmn_tabs_t **)ptr);
}

/**
 * @brief Creates a new tabbed container widget.
 * @param out_tabs Pointer to store the created tabs widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_create(cmn_tabs_t **out_tabs) {
  return cmn_widget_alloc_and_init(sizeof(cmn_tabs_t), CMN_WIDGET_KIND_TABS,
                                   destroy_tabs_adapter, (void **)out_tabs);
}

/**
 * @brief Appends a tab page with a title and child content widget.
 * @param tabs The tabs container to modify.
 * @param title Title label of the tab page.
 * @param content Child widget or container for the tab page (may be NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_add_tab(cmn_tabs_t *tabs, const char *title,
                             void *content) {
  uint32_t slot;
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (title == NULL) {
    return CMN_ERR_INVAL;
  }
  if (tabs->count >= CMN_WIDGET_MAX_ITEMS) {
    return CMN_ERR_NOMEM;
  }
  slot = tabs->count;
  rc = cmn_strcpy_s(tabs->titles[slot], sizeof(tabs->titles[slot]), title);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  tabs->contents[slot] = content;
  tabs->count++;
  return cmn_backend_widget_sync(&tabs->base);
}

/**
 * @brief Gets the number of tabs in a tabbed container.
 * @param tabs The tabs container to query.
 * @param out_count Pointer to store the tab count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_get_count(const cmn_tabs_t *tabs, uint32_t *out_count) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_count = tabs->count;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the title of a tab page by index.
 * @param tabs The tabs container to query.
 * @param index Zero-based tab index.
 * @param out_title Pointer to store the tab title string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_get_tab_title(const cmn_tabs_t *tabs, uint32_t index,
                                   const char **out_title) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_title == NULL || index >= tabs->count) {
    return CMN_ERR_INVAL;
  }
  *out_title = tabs->titles[index];
  return CMN_SUCCESS;
}

/**
 * @brief Gets the content widget associated with a tab page.
 * @param tabs The tabs container to query.
 * @param index Zero-based tab index.
 * @param out_content Pointer to store the content widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_get_tab_content(const cmn_tabs_t *tabs, uint32_t index,
                                     void **out_content) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_content == NULL || index >= tabs->count) {
    return CMN_ERR_INVAL;
  }
  *out_content = tabs->contents[index];
  return CMN_SUCCESS;
}

/**
 * @brief Selects the active tab page by index.
 * @param tabs The tabs container to modify.
 * @param index Zero-based tab index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_set_selected(cmn_tabs_t *tabs, uint32_t index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index >= tabs->count) {
    return CMN_ERR_INVAL;
  }
  tabs->selected = index;
  return cmn_backend_widget_sync(&tabs->base);
}

/**
 * @brief Gets the active tab page index.
 * @param tabs The tabs container to query.
 * @param out_index Pointer to store the active tab index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_get_selected(const cmn_tabs_t *tabs, uint32_t *out_index) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_index == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_index = tabs->selected;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the tab selection callback.
 * @param tabs The tabs container to modify.
 * @param cb Callback function invoked when active tab changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_set_on_select(cmn_tabs_t *tabs, cmn_tabs_select_fn cb,
                                   void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  tabs->on_select = cb;
  tabs->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the tab selection callback.
 * @param tabs The tabs container to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_trigger_select(cmn_tabs_t *tabs) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tabs, CMN_WIDGET_KIND_TABS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (tabs->on_select != NULL) {
    return tabs->on_select(tabs->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_tabs_t` to a `cmn_widget_t`.
 * @param tabs The tabs container instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_as_widget(cmn_tabs_t *tabs, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(tabs, CMN_WIDGET_KIND_TABS,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a tabs container and frees its memory.
 * @param tabs Pointer to the tabs pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tabs_destroy(cmn_tabs_t **tabs) {
  return cmn_widget_destroy_extended((void **)tabs, CMN_WIDGET_KIND_TABS);
}

/* --- SplitView Container --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_splitview_t`.
 * @param ptr Address of the split view pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_splitview_adapter(void **ptr) {
  return cmn_splitview_destroy((cmn_splitview_t **)ptr);
}

/**
 * @brief Creates a horizontal split view with a horizontal divider.
 * @param out_splitview Pointer to store the created split view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_create_horizontal(cmn_splitview_t **out_splitview) {
  cmn_error_e rc;
  rc = cmn_widget_alloc_and_init(
      sizeof(cmn_splitview_t), CMN_WIDGET_KIND_SPLITVIEW,
      destroy_splitview_adapter, (void **)out_splitview);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_splitview)->pos = 0.5;
  (*out_splitview)->pane_visible[0] = CMN_TRUE;
  (*out_splitview)->pane_visible[1] = CMN_TRUE;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a vertical split view with a vertical divider.
 * @param out_splitview Pointer to store the created split view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_create_vertical(cmn_splitview_t **out_splitview) {
  cmn_error_e rc;
  rc = cmn_splitview_create_horizontal(out_splitview);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_splitview)->vertical = CMN_TRUE;
  return cmn_backend_widget_sync(&(*out_splitview)->base);
}

/**
 * @brief Queries whether a split view uses a vertical divider.
 * @param splitview The split view to query.
 * @param out_vertical Pointer receiving `CMN_TRUE` if vertical.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_is_vertical(const cmn_splitview_t *splitview,
                                      cmn_bool_t *out_vertical) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_vertical == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_vertical = splitview->vertical;
  return CMN_SUCCESS;
}

/**
 * @brief Attaches the two child panes of a split view.
 * @param splitview The split view to modify.
 * @param child0 First pane child widget.
 * @param child1 Second pane child widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_set_children(cmn_splitview_t *splitview, void *child0,
                                       void *child1) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_widget_validate_any(child0);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_widget_validate_any(child1);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  splitview->child0 = child0;
  splitview->child1 = child1;
  return cmn_backend_widget_sync(&splitview->base);
}

/**
 * @brief Gets the two child panes of a split view.
 * @param splitview The split view to query.
 * @param out_child0 Pointer to store the first pane widget.
 * @param out_child1 Pointer to store the second pane widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_get_children(const cmn_splitview_t *splitview,
                                       void **out_child0, void **out_child1) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_child0 == NULL || out_child1 == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_child0 = splitview->child0;
  *out_child1 = splitview->child1;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the normalized divider position (`[0.0, 1.0]`) of a split view.
 * @param splitview The split view to modify.
 * @param pos Normalized divider ratio in `[0.0, 1.0]`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_set_pos(cmn_splitview_t *splitview, double pos) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (pos < 0.0 || pos > 1.0) {
    return CMN_ERR_INVAL;
  }
  splitview->pos = pos;
  return cmn_backend_widget_sync(&splitview->base);
}

/**
 * @brief Gets the normalized divider position (`[0.0, 1.0]`) of a split view.
 * @param splitview The split view to query.
 * @param out_pos Pointer to store the divider ratio.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_get_pos(const cmn_splitview_t *splitview,
                                  double *out_pos) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_pos == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_pos = splitview->pos;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the visibility of pane `0` or pane `1`.
 * @param splitview The split view to modify.
 * @param pane_index Pane index (`0` or `1`).
 * @param visible `CMN_TRUE` if visible, `CMN_FALSE` if collapsed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_set_pane_visible(cmn_splitview_t *splitview,
                                           int pane_index, cmn_bool_t visible) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)pane_index > 1u ||
      (visible != CMN_FALSE && visible != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  splitview->pane_visible[pane_index] = visible;
  return cmn_backend_widget_sync(&splitview->base);
}

/**
 * @brief Gets the visibility of pane `0` or pane `1`.
 * @param splitview The split view to query.
 * @param pane_index Pane index (`0` or `1`).
 * @param out_visible Pointer receiving `CMN_TRUE` if visible.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_get_pane_visible(const cmn_splitview_t *splitview,
                                           int pane_index,
                                           cmn_bool_t *out_visible) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(splitview, CMN_WIDGET_KIND_SPLITVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)pane_index > 1u || out_visible == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_visible = splitview->pane_visible[pane_index];
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_splitview_t` to a `cmn_widget_t`.
 * @param splitview The split view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_as_widget(cmn_splitview_t *splitview,
                                    cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(splitview, CMN_WIDGET_KIND_SPLITVIEW,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a split view and frees its memory.
 * @param splitview Pointer to the split view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_splitview_destroy(cmn_splitview_t **splitview) {
  return cmn_widget_destroy_extended((void **)splitview,
                                     CMN_WIDGET_KIND_SPLITVIEW);
}

/* --- ColorPicker Dialog --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_colorpicker_t`.
 * @param ptr Address of the color picker pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_colorpicker_adapter(void **ptr) {
  return cmn_colorpicker_destroy((cmn_colorpicker_t **)ptr);
}

/**
 * @brief Creates a new native color picker dialog.
 * @param out_colorpicker Pointer to store the created color picker.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_create(cmn_colorpicker_t **out_colorpicker) {
  cmn_error_e rc;
  rc = cmn_widget_alloc_and_init(
      sizeof(cmn_colorpicker_t), CMN_WIDGET_KIND_COLORPICKER,
      destroy_colorpicker_adapter, (void **)out_colorpicker);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_colorpicker)->rgba = 0x000000FFu;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the packed RGBA (`0xRRGGBBAA`) color of a color picker.
 * @param colorpicker The color picker to modify.
 * @param rgba Packed 32-bit RGBA color value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_set_color(cmn_colorpicker_t *colorpicker,
                                      uint32_t rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(colorpicker, CMN_WIDGET_KIND_COLORPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  colorpicker->rgba = rgba;
  return cmn_backend_widget_sync(&colorpicker->base);
}

/**
 * @brief Gets the packed RGBA (`0xRRGGBBAA`) color of a color picker.
 * @param colorpicker The color picker to query.
 * @param out_rgba Pointer to store the packed 32-bit RGBA color value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_get_color(const cmn_colorpicker_t *colorpicker,
                                      uint32_t *out_rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(colorpicker, CMN_WIDGET_KIND_COLORPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_rgba == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_rgba = colorpicker->rgba;
  return CMN_SUCCESS;
}

/**
 * @brief Shows the native color picker dialog.
 * @param colorpicker The color picker dialog to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_show_dialog(cmn_colorpicker_t *colorpicker) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(colorpicker, CMN_WIDGET_KIND_COLORPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_backend_widget_sync(&colorpicker->base);
}

/**
 * @brief Sets the color change callback for a color picker.
 * @param colorpicker The color picker to modify.
 * @param cb Callback function invoked when a color is chosen.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_set_on_change(cmn_colorpicker_t *colorpicker,
                                          cmn_colorpicker_change_fn cb,
                                          void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(colorpicker, CMN_WIDGET_KIND_COLORPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  colorpicker->on_change = cb;
  colorpicker->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the color change callback.
 * @param colorpicker The color picker to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_trigger_change(cmn_colorpicker_t *colorpicker) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(colorpicker, CMN_WIDGET_KIND_COLORPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (colorpicker->on_change != NULL) {
    return colorpicker->on_change(colorpicker->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a color picker and frees its memory.
 * @param colorpicker Pointer to the color picker pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_colorpicker_destroy(cmn_colorpicker_t **colorpicker) {
  return cmn_widget_destroy_extended((void **)colorpicker,
                                     CMN_WIDGET_KIND_COLORPICKER);
}
