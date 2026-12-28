// SPDX-License-Identifier: MIT

#include "pax_gfx.h"
#include "pax_gui.h"
#include "testcase.h"

#include <string.h>

static int callback_count = 0;

static void count_callback(pgui_elem_t *elem) {
    (void)elem;
    callback_count++;
}

static pgui_resp_t send(pgui_elem_t *elem, pgui_event_type_t type, pgui_input_t input, char value) {
    pgui_event_t event = {.type = type, .input = input, .value = value, .modkeys = 0};
    return pgui_event((pax_vec2i){320, 240}, elem, NULL, event);
}

static pgui_resp_t press(pgui_elem_t *elem, pgui_input_t input) {
    return send(elem, PGUI_EVENT_TYPE_PRESS, input, 0);
}

static pgui_resp_t type(pgui_elem_t *elem, char c) {
    pgui_resp_t resp = send(elem, PGUI_EVENT_TYPE_PRESS, PGUI_INPUT_NONE, c);
    send(elem, PGUI_EVENT_TYPE_RELEASE, PGUI_INPUT_NONE, c);
    return resp;
}

static bool digits_only(char c) {
    return c >= '0' && c <= '9';
}

static pgui_elem_t *new_textbox(char const *initial) {
    pgui_elem_t *box = pgui_new_textbox(count_callback);
    pgui_set_text(box, initial);
    pgui_calc_layout((pax_vec2i){320, 240}, box, NULL);
    return box;
}

// Edit on select: typing works without ACCEPT first, with the cursor at the end.
static int test_edit_on_select(void) {
    pgui_elem_t *box = new_textbox("abc");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    TEST_ASSERT(type(box, 'd') == PGUI_RESP_CAPTURED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcd") == 0, "text is '%s'", pgui_get_text(box));
    TEST_ASSERT(pgui_textbox_get_cursor(box) == 4);

    // Selection keys are left to the parent.
    TEST_ASSERT(press(box, PGUI_INPUT_UP) == PGUI_RESP_IGNORED);
    TEST_ASSERT(press(box, PGUI_INPUT_DOWN) == PGUI_RESP_IGNORED);
    TEST_ASSERT(press(box, PGUI_INPUT_NEXT) == PGUI_RESP_IGNORED);
    TEST_ASSERT(press(box, PGUI_INPUT_PREV) == PGUI_RESP_IGNORED);

    // Cursor keys stay with the textbox.
    TEST_ASSERT(press(box, PGUI_INPUT_LEFT) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(pgui_textbox_get_cursor(box) == 3);
    pgui_delete(box);
    TEST_OK();
}

// Without the flag the textbox still needs ACCEPT to start editing.
static int test_without_flag(void) {
    pgui_elem_t *box = new_textbox("abc");
    TEST_ASSERT(type(box, 'd') == PGUI_RESP_IGNORED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abc") == 0);
    TEST_ASSERT(press(box, PGUI_INPUT_UP) == PGUI_RESP_IGNORED);
    pgui_delete(box);
    TEST_OK();
}

// ACCEPT commits (callback) and keeps editing; BACK reverts unsaved changes, then is left to the parent.
static int test_commit_and_revert(void) {
    pgui_elem_t *box = new_textbox("abc");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    callback_count = 0;
    type(box, 'd');
    TEST_ASSERT(pgui_textbox_is_modified(box));
    TEST_ASSERT(press(box, PGUI_INPUT_ACCEPT) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(callback_count == 1);
    TEST_ASSERT(!pgui_textbox_is_modified(box));
    TEST_ASSERT(pgui_get_flags(box) & PGUI_FLAG_ACTIVE, "still editing after ACCEPT");

    type(box, 'e');
    TEST_ASSERT(press(box, PGUI_INPUT_BACK) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcd") == 0, "text is '%s'", pgui_get_text(box));
    TEST_ASSERT(pgui_textbox_get_cursor(box) == 4);
    TEST_ASSERT(press(box, PGUI_INPUT_BACK) == PGUI_RESP_IGNORED);
    TEST_ASSERT(callback_count == 1);
    pgui_delete(box);
    TEST_OK();
}

// Backspace sent as BACK with a '\b' value (as pax-sdl does) deletes instead of reverting.
static int test_backspace_as_back(void) {
    pgui_elem_t *box = new_textbox("abc");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    type(box, 'd');
    TEST_ASSERT(send(box, PGUI_EVENT_TYPE_PRESS, PGUI_INPUT_BACK, '\b') == PGUI_RESP_CAPTURED);
    send(box, PGUI_EVENT_TYPE_RELEASE, PGUI_INPUT_BACK, '\b');
    TEST_ASSERT(strcmp(pgui_get_text(box), "abc") == 0, "text is '%s'", pgui_get_text(box));
    TEST_ASSERT(send(box, PGUI_EVENT_TYPE_PRESS, PGUI_INPUT_BACK, '\b') == PGUI_RESP_CAPTURED);
    send(box, PGUI_EVENT_TYPE_RELEASE, PGUI_INPUT_BACK, '\b');
    TEST_ASSERT(strcmp(pgui_get_text(box), "ab") == 0, "text is '%s'", pgui_get_text(box));
    TEST_ASSERT(pgui_get_flags(box) & PGUI_FLAG_ACTIVE, "still editing after backspace");
    pgui_delete(box);

    // The same without edit on select.
    box = new_textbox("abc");
    pgui_textbox_begin(box);
    TEST_ASSERT(send(box, PGUI_EVENT_TYPE_PRESS, PGUI_INPUT_BACK, '\b') == PGUI_RESP_CAPTURED);
    send(box, PGUI_EVENT_TYPE_RELEASE, PGUI_INPUT_BACK, '\b');
    TEST_ASSERT(strcmp(pgui_get_text(box), "ab") == 0, "text is '%s'", pgui_get_text(box));
    TEST_ASSERT(pgui_get_flags(box) & PGUI_FLAG_ACTIVE, "still editing after backspace");
    pgui_delete(box);
    TEST_OK();
}

// Maximum length and input filter.
static int test_limits(void) {
    pgui_elem_t *box = new_textbox("abcd");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    pgui_textbox_set_max_len(box, 5);
    TEST_ASSERT(type(box, 'x') == PGUI_RESP_CAPTURED);
    TEST_ASSERT(type(box, 'y') == PGUI_RESP_CAPTURED_ERR);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcdx") == 0);
    pgui_delete(box);

    box = new_textbox("");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    pgui_textbox_set_filter(box, digits_only);
    TEST_ASSERT(type(box, 'a') == PGUI_RESP_CAPTURED_ERR);
    TEST_ASSERT(type(box, '7') == PGUI_RESP_CAPTURED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "7") == 0);
    pgui_delete(box);
    TEST_OK();
}

// pgui_commit() reaches the edited textbox through the selected children.
static int test_forced_commit(void) {
    pgui_elem_t *root  = pgui_new_box();
    pgui_elem_t *label = pgui_new_text("label");
    pgui_elem_t *box   = pgui_new_textbox(count_callback);
    pgui_set_text(box, "abc");
    pgui_child_append(root, label);
    pgui_child_append(root, box);
    pgui_set_selection(root, 1);
    callback_count = 0;

    TEST_ASSERT(!pgui_commit(root), "nothing to commit before editing");
    pgui_textbox_begin(box);
    pgui_calc_layout((pax_vec2i){320, 240}, root, NULL);
    pgui_event_t event = {.type = PGUI_EVENT_TYPE_PRESS, .input = PGUI_INPUT_NONE, .value = 'd'};
    pgui_event((pax_vec2i){320, 240}, root, NULL, event);
    TEST_ASSERT(pgui_textbox_is_modified(box));
    TEST_ASSERT(pgui_commit(root));
    TEST_ASSERT(callback_count == 1);
    TEST_ASSERT(!pgui_textbox_is_modified(box));

    pgui_textbox_end(box);
    TEST_ASSERT(!pgui_commit(root), "nothing to commit after editing ended");
    pgui_delete_recursive(root);
    TEST_OK();
}

// pgui_set_text() keeps the cursor inside the new text.
static int test_set_text_clamps_cursor(void) {
    pgui_elem_t *box = new_textbox("abcdef");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    pgui_textbox_begin(box);
    TEST_ASSERT(pgui_textbox_get_cursor(box) == 6);
    pgui_set_text(box, "ab");
    TEST_ASSERT(pgui_textbox_get_cursor(box) == 2);
    TEST_ASSERT(type(box, 'c') == PGUI_RESP_CAPTURED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abc") == 0);
    pgui_delete(box);
    TEST_OK();
}

// An inactive textbox stops editing (and keeps its other flags).
static int test_inactive_stops_editing(void) {
    pgui_elem_t *box = new_textbox("abc");
    pgui_textbox_begin(box);
    pgui_enable_flags(box, PGUI_FLAG_INACTIVE | PGUI_FLAG_NOBORDER);
    type(box, 'd');
    TEST_ASSERT(!(pgui_get_flags(box) & PGUI_FLAG_ACTIVE));
    TEST_ASSERT(pgui_get_flags(box) & PGUI_FLAG_NOBORDER);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abc") == 0);
    pgui_delete(box);
    TEST_OK();
}

// Navigating away from an edit-on-select textbox ends the edit: on return, BACK doesn't undo the earlier changes.
static int test_navigate_away_ends_edit(void) {
    pgui_elem_t *grid  = pgui_new_grid2(1, 2);
    pgui_elem_t *box   = pgui_new_textbox(count_callback);
    pgui_elem_t *other = pgui_new_textbox(count_callback);
    pgui_set_text(box, "abc");
    pgui_set_text(other, "xyz");
    pgui_enable_flags(box, PGUI_FLAG_EDIT_ON_SELECT);
    pgui_enable_flags(other, PGUI_FLAG_EDIT_ON_SELECT);
    pgui_child_append(grid, box);
    pgui_child_append(grid, other);
    pgui_set_selection(grid, 0);
    pgui_calc_layout((pax_vec2i){320, 240}, grid, NULL);

    type(grid, 'd');
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcd") == 0, "text is '%s'", pgui_get_text(box));
    TEST_ASSERT(press(grid, PGUI_INPUT_DOWN) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(pgui_get_selection(grid) == 1);
    TEST_ASSERT(!(pgui_get_flags(box) & PGUI_FLAG_ACTIVE), "still editing after navigating away");
    TEST_ASSERT(press(grid, PGUI_INPUT_UP) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(pgui_get_selection(grid) == 0);

    // Nothing to revert in this edit: BACK is left to the parent and the text stays.
    TEST_ASSERT(press(grid, PGUI_INPUT_BACK) == PGUI_RESP_IGNORED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcd") == 0, "text is '%s'", pgui_get_text(box));

    // Changes made in this edit are still reverted.
    type(grid, 'e');
    TEST_ASSERT(press(grid, PGUI_INPUT_BACK) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcd") == 0, "text is '%s'", pgui_get_text(box));

    // The same with NEXT / PREV.
    type(grid, 'f');
    TEST_ASSERT(press(grid, PGUI_INPUT_NEXT) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(press(grid, PGUI_INPUT_PREV) == PGUI_RESP_CAPTURED);
    TEST_ASSERT(press(grid, PGUI_INPUT_BACK) == PGUI_RESP_IGNORED);
    TEST_ASSERT(strcmp(pgui_get_text(box), "abcdf") == 0, "text is '%s'", pgui_get_text(box));
    pgui_delete_recursive(grid);
    TEST_OK();
}

static int test_textbox(pax_buf_t *gfx) {
    (void)gfx;
    TEST_RETRHOW(test_edit_on_select());
    TEST_RETRHOW(test_without_flag());
    TEST_RETRHOW(test_commit_and_revert());
    TEST_RETRHOW(test_backspace_as_back());
    TEST_RETRHOW(test_limits());
    TEST_RETRHOW(test_forced_commit());
    TEST_RETRHOW(test_set_text_clamps_cursor());
    TEST_RETRHOW(test_inactive_stops_editing());
    TEST_RETRHOW(test_navigate_away_ends_edit());
    TEST_OK();
}

int main(int argc, char **argv) {
    return test_wrapper(argc, argv, test_textbox);
}
