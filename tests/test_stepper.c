#include "test_common.h"
#include "ui/ui.h"
#include <string.h>

static int test_layout_and_clicks(void)
{
    fractus_ui_stepper row;
    fractus_ui_numeric_field field = {0};
    fractus_ui_context ui;
    fractus_ui_menu_option options[2];
    TEST_ASSERT(fractus_ui_init(&ui, (fractus_size_u32){640,480}) == FRACTUS_STATUS_OK, "Init UI");
    TEST_ASSERT(fractus_ui_stepper_init(&row, &field, "Nivel", 140, 499, 103, 48, 1) == FRACTUS_STATUS_OK, "Layout");
    TEST_ASSERT(row.label_position.x == 150 && row.label_position.y == 108, "Label position");
    TEST_ASSERT(field.bounds.x == 372 && field.bounds.width == 48 &&
        field.bounds.y == 103 && field.bounds.height == 20, "Field bounds");
    fractus_ui_stepper_options(&row, options);
    for (int i = 0; i < 2; ++i) {
        fractus_rect_i32 b = options[i].bounds;
        TEST_ASSERT(b.x == 425 + 35*i && b.y == 103 && b.width == 30 && b.height == 20, "Exact hitbox");
        TEST_ASSERT(!memcmp(&b, &row.buttons[i].bounds, sizeof b), "Same rectangle for paint and input");
        TEST_ASSERT(!fractus_ui_point_in_rect((fractus_point_i32){b.x+30,b.y}, b) &&
            !fractus_ui_point_in_rect((fractus_point_i32){b.x,b.y+20}, b), "No extra pixel");
        int selected, cancelled;
        fractus_ui_begin_frame(&ui);
        ui.press_pending = ui.press_event.buttons.left = 1;
        ui.press_event.position = (fractus_point_i32){b.x,b.y};
        fractus_ui_menu(&ui, options, 2, &selected, &cancelled);
        fractus_ui_begin_frame(&ui);
        ui.release_pending = ui.release_event.buttons.left = 1;
        ui.release_event.position = (fractus_point_i32){b.x+29,b.y+19};
        TEST_ASSERT(fractus_ui_menu(&ui, options, 2, &selected, &cancelled) && selected == i && !cancelled,
            "Both corners belong to the same button");
    }
    TEST_ASSERT(fractus_ui_stepper_init(&row, &field, "Nivel", 20, 120, 103, 48, 1) ==
        FRACTUS_STATUS_INVALID_ARGUMENT, "Reject undersized row");
    fractus_ui_shutdown(&ui);
    return 1;
}

static int test_steps(void)
{
    fractus_ui_stepper row;
    fractus_ui_numeric_field field;
    fractus_ui_stepper_init(&row, &field, "Nivel", 140, 499, 103, 48, 1);
    fractus_ui_numeric_field_init_int(&field, field.bounds, 11, 4, 12);
    TEST_ASSERT(fractus_ui_stepper_apply(&row, FRACTUS_UI_STEP_PLUS) == FRACTUS_STATUS_OK &&
        !strcmp(field.text,"12"), "Increment");
    fractus_ui_stepper_apply(&row, FRACTUS_UI_STEP_PLUS);
    TEST_ASSERT(!strcmp(field.text,"12"), "Upper limit");
    fractus_ui_numeric_field_begin_edit(&field);
    strcpy(field.text, "6");
    fractus_ui_stepper_init(&row, &field, "Nivel", 193, 420, 129, 60, 1);
    TEST_ASSERT(field.editing && !strcmp(field.text,"6") && field.bounds.width == 60, "Layout preserves edit");
    fractus_ui_stepper_apply(&row, FRACTUS_UI_STEP_MINUS);
    TEST_ASSERT(!field.editing && !strcmp(field.text,"5"), "Step from typed value");
    fractus_ui_numeric_field_begin_edit(&field);
    field.text[0] = 0;
    TEST_ASSERT(fractus_ui_stepper_apply(&row, FRACTUS_UI_STEP_PLUS) == FRACTUS_STATUS_ERROR &&
        field.editing && !field.text[0], "Invalid edit remains correctable");
    fractus_ui_numeric_field_cancel_edit(&field);
    TEST_ASSERT(!strcmp(field.text,"5"), "Cancel restores committed value");
    fractus_ui_stepper_init(&row, &field, "X", 428, 618, 163, 48, 0.1);
    fractus_ui_numeric_field_init_float(&field, field.bounds, -0.3, -0.3, 1, 3);
    fractus_ui_stepper_apply(&row, FRACTUS_UI_STEP_MINUS);
    TEST_ASSERT(!strcmp(field.text,"-0.300"), "Lower limit and precision");
    for (int i = 0; i < 3; ++i) fractus_ui_stepper_apply(&row, FRACTUS_UI_STEP_PLUS);
    TEST_ASSERT(!strcmp(field.text,"0.000"), "No negative zero");
    return 1;
}

static int test_draw(void)
{
    fractus_framebuffer fb;
    fractus_font_library fonts;
    fractus_ui_stepper row;
    fractus_ui_numeric_field field;
    TEST_ASSERT(fractus_framebuffer_init(&fb, (fractus_size_u32){640,480}) == FRACTUS_STATUS_OK, "Init drawing");
    TEST_ASSERT(fractus_font_library_load_archive(&fonts, FRACTUS_FONT_PATH) == FRACTUS_STATUS_OK, "Load fonts");
    fractus_ui_stepper_init(&row, &field, "Nivel", 140, 499, 103, 48, 1);
    fractus_ui_numeric_field_init_int(&field, field.bounds, 10, 4, 12);
    for (int active = -1; active < 2; ++active) {
        fractus_framebuffer_clear(&fb, 42);
        TEST_ASSERT(fractus_ui_draw_stepper(&fb, &fonts, &row, active) == FRACTUS_STATUS_OK, "Draw row");
        const uint8_t *line = fb.index_pixels + 113*fb.pitch_pixels;
        for (int x = 420; x < 500; ++x) {
            int inside = (x >= 425 && x < 455) || (x >= 460 && x < 490);
            TEST_ASSERT((line[x] != 42) == inside, "Button width, gaps and margin");
        }
        for (int y = 102; y <= 123; ++y)
            TEST_ASSERT((fb.index_pixels[y*fb.pitch_pixels+430] != 42) == (y >= 103 && y < 123), "Button height");
    }
    fractus_font_library_shutdown(&fonts);
    fractus_framebuffer_shutdown(&fb);
    return 1;
}

int main(void)
{
    TEST_RUN(test_layout_and_clicks);
    TEST_RUN(test_steps);
    TEST_RUN(test_draw);
    TEST_REPORT();
}
