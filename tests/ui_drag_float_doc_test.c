/* Compiles and runs the examples of docs/UI_DRAG_FLOAT.md (extracted by
 * tools/extract_doc_examples.py) over the navigation renderer fixture. */
#define main navigation_suite_main
#include "ui_navigation_test.c"
#undef main

static int undo_count;
static float undo_before;
void undo_push_float(float *target, float before) { (void)target; ++undo_count; undo_before = before; }

#include "ui_drag_float_doc_examples.c"

typedef void (*DrawFn)(void);
static void frame_at(DrawFn draw, float x, float y, bool down, const InputKeyEvent *events, size_t count) {
  UIFrameInput f = {.width = 640, .height = 480, .mouse_x = x, .mouse_y = y, .mouse_down = down,
                    .delta_time = .016f, .events = events, .event_count = count};
  CHECK(ui_begin_frame_input(&f)); draw(); ui_end_frame();
}
/* Press at (x,y), drag by dx in steps, release. */
static void drag(DrawFn draw, float x, float y, float dx) {
  frame_at(draw, x, y, false, NULL, 0); frame_at(draw, x, y, true, NULL, 0);
  frame_at(draw, x + (dx > 0 ? 3 : -3), y, true, NULL, 0);
  frame_at(draw, x + (dx > 0 ? 3 : -3) + dx, y, true, NULL, 0);
  frame_at(draw, x + (dx > 0 ? 3 : -3) + dx, y, false, NULL, 0);
}
static bool near(float a, float b) { return fabsf(a - b) < 1e-3f; }

static void roughness_frame(void) { draw_roughness(font); }
static void light_frame(void) { draw_light_panel(font, 1); }
static void exposure_frame(void) { draw_exposure(font); }
static Modifiers modifiers;
static void position_frame(void) { draw_position(font, &modifiers); }
static void transform_frame(void) { draw_transform(font, 1); }
static void samples_frame(void) { draw_samples(font); }
static void yaw_frame(void) { draw_yaw(font); }

int main(void) {
  UIContext *c = context();
  drag(roughness_frame, 90, 32, 20); CHECK(near(roughness, .6f));
  label_count = 0; frame_at(light_frame, -20, -20, false, NULL, 0);
  bool found = false; for (int i = 0; i < label_count; ++i) found |= !strcmp(label_trace[i], "Intensità");
  CHECK(found);

  /* One undo step per gesture, with the value from before it. */
  drag(exposure_frame, 100, 112, 100); CHECK(near(exposure, 2) && undo_count == 1 && undo_before == 1);
  CHECK(!exposure_gesture);
  drag(exposure_frame, 100, 112, -50); CHECK(near(exposure, 1.5f) && undo_count == 2 && near(undo_before, 2));

  /* Shift held: a tenth of the speed. The release restores it. */
  InputKeyEvent shift = key(PLATFORM_KEY_LEFT_SHIFT, PLATFORM_MOD_SHIFT);
  modifiers_update(&modifiers, &shift, 1, false); CHECK(modifiers.shift);
  drag(position_frame, 80, 152, 100); CHECK(near(position_x, .5f));
  InputKeyEvent release = {.kind = INPUT_KEY, .key = PLATFORM_KEY_LEFT_SHIFT, .action = PLATFORM_RELEASE};
  modifiers_update(&modifiers, &release, 1, false); CHECK(!modifiers.shift);
  modifiers_update(&modifiers, &shift, 1, false); modifiers_update(&modifiers, NULL, 0, true);
  CHECK(!modifiers.shift && !modifiers.control);
  drag(position_frame, 80, 152, 100); CHECK(near(position_x, 5.5f));

  /* The three components are independent fields. */
  frame_at(transform_frame, -20, -20, false, NULL, 0);
  UIPropertyLayout probe = ui_property_layout_begin(20, 200, 360, 1);
  float row_y = probe.y + probe.row_height * .5f, first_x = probe.x + probe.label_width + 10;
  drag(transform_frame, first_x, row_y, 100); CHECK(near(position.x, 1) && position.y == 1 && position.z == 0);

  /* Integer: rounded, and slow drags still accumulate (10 px per unit). */
  drag(samples_frame, 60, 252, 50); CHECK(sample_count == 21);
  drag(samples_frame, 60, 252, 4); CHECK(sample_count == 21);
  frame_at(samples_frame, 60, 252, false, NULL, 0); frame_at(samples_frame, 60, 252, true, NULL, 0);
  for (int x = 1; x <= 30; ++x) frame_at(samples_frame, 63 + x, 252, true, NULL, 0);
  frame_at(samples_frame, 93, 252, false, NULL, 0); CHECK(sample_count == 24);

  /* Degrees in the field, radians in the model. */
  drag(yaw_frame, 80, 292, 180); CHECK(near(yaw_radians, 90.0f / 57.29577951f));

  CHECK(ui_context_error(c).code == UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
  puts("UI drag float doc examples: PASS (minimal, property rows, undo per gesture, modifiers, float3, integer, units)");
  return 0;
}
