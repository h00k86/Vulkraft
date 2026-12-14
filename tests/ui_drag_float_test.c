/* ui_drag_float over the deterministic navigation renderer fixture. */
#define main navigation_suite_main
#include "ui_navigation_test.c"
#undef main

static const UIRect field_bounds={100,100,160,24};
static float value;
static UIDragFloatOptions drag_options={.speed=.01f,.decimals=-1};
static UIDragResult drag_frame(float x,bool down,const InputKeyEvent *events,size_t count) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=x,.mouse_y=112,.mouse_down=down,.delta_time=.016f,
                 .events=events,.event_count=count};
  CHECK(ui_begin_frame_input(&f));
  UIDragResult r=ui_drag_float("drag",font,field_bounds,&value,-10,10,&drag_options);
  button("other",300,false);
  ui_end_frame(); return r;
}
static UIDragResult key_frame(InputKeyEvent e) { return drag_frame(-20,false,&e,1); }
static bool near(float a,float b) { return fabsf(a-b)<1e-4f; }

static void dragging(void) {
  UIContext *c=context(); value=1;
  drag_frame(150,false,NULL,0);
  UIDragResult r=drag_frame(150,true,NULL,0); CHECK(!r.changed&&!r.drag_started);
  /* Below the 3 px threshold nothing changes: it may still be a click. */
  r=drag_frame(152,true,NULL,0); CHECK(!r.changed&&!r.drag_started&&value==1);
  /* Past it the drag starts, rebased so the value does not jump. */
  r=drag_frame(153,true,NULL,0); CHECK(r.drag_started&&!r.changed&&value==1);
  r=drag_frame(253,true,NULL,0); CHECK(r.changed&&!r.drag_started&&near(value,2));
  /* Computed from the value at the press: going back restores it exactly. */
  r=drag_frame(153,true,NULL,0); CHECK(r.changed&&value==1);
  /* Clamped, and the drag continues outside the field. */
  r=drag_frame(2000,true,NULL,0); CHECK(value==10);
  r=drag_frame(2000,false,NULL,0); CHECK(r.drag_ended&&!r.editing&&value==10);
  r=drag_frame(150,false,NULL,0); CHECK(!r.drag_ended&&!r.editing);
  /* The host changes speed for its own modifiers: fine drag. */
  value=0; drag_options.speed=.001f;
  drag_frame(150,true,NULL,0); drag_frame(160,true,NULL,0); drag_frame(260,true,NULL,0);
  CHECK(near(value,.1f));
  /* Switching speed mid-drag continues from the current value, no jump. */
  drag_options.speed=.01f; r=drag_frame(260,true,NULL,0); CHECK(!r.changed&&near(value,.1f));
  drag_frame(270,true,NULL,0); CHECK(near(value,.2f));
  drag_frame(270,false,NULL,0);
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
}
static void click_to_edit(void) {
  UIContext *c=context(); value=1;
  drag_frame(150,false,NULL,0); drag_frame(150,true,NULL,0);
  UIDragResult r=drag_frame(150,false,NULL,0); CHECK(r.editing&&!r.drag_ended&&value==1);
  /* Ctrl+A clears the editor, then the typed value is confirmed with Enter. */
  r=key_frame(key(PLATFORM_KEY_A,PLATFORM_MOD_CONTROL)); CHECK(r.editing);
  key_frame(character('2')); key_frame(character('.')); key_frame(character('5'));
  r=key_frame(key(PLATFORM_KEY_ENTER,0)); CHECK(r.changed&&!r.editing&&value==2.5f);
  /* Clamped like ui_float_field. */
  drag_frame(150,true,NULL,0); drag_frame(150,false,NULL,0);
  key_frame(key(PLATFORM_KEY_A,PLATFORM_MOD_CONTROL)); key_frame(character('9')); key_frame(character('9'));
  r=key_frame(key(PLATFORM_KEY_ENTER,0)); CHECK(r.changed&&value==10);
  /* Escape restores the value from before the edit. */
  drag_frame(150,true,NULL,0); drag_frame(150,false,NULL,0);
  key_frame(key(PLATFORM_KEY_A,PLATFORM_MOD_CONTROL)); key_frame(character('3'));
  r=key_frame(key(PLATFORM_KEY_ESCAPE,0)); CHECK(!r.editing&&value==10);
  /* After editing, dragging works again. */
  drag_frame(150,true,NULL,0); drag_frame(146,true,NULL,0); r=drag_frame(46,true,NULL,0);
  CHECK(r.changed&&near(value,9)); drag_frame(46,false,NULL,0);
  CHECK(ui_context_destroy(c));
}
static void keyboard(void) {
  UIContext *c=context(); value=0;
  drag_frame(-20,false,NULL,0);
  key_frame(key(PLATFORM_KEY_TAB,0)); focus("drag");
  UIDragResult r=key_frame(key(PLATFORM_KEY_RIGHT,0)); CHECK(r.changed&&near(value,.1f));
  r=key_frame(key(PLATFORM_KEY_RIGHT,PLATFORM_MOD_SHIFT)); CHECK(near(value,.11f));
  r=key_frame(key(PLATFORM_KEY_LEFT,PLATFORM_MOD_CONTROL)); CHECK(near(value,-.89f));
  for(int i=0;i<20;++i) key_frame(key(PLATFORM_KEY_LEFT,PLATFORM_MOD_CONTROL));
  CHECK(value==-10);
  /* Enter opens the editor; Tab still leaves the field. */
  r=key_frame(key(PLATFORM_KEY_ENTER,0)); CHECK(r.editing);
  r=key_frame(key(PLATFORM_KEY_ESCAPE,0)); CHECK(!r.editing&&value==-10); focus("drag");
  /* Typing replaces the value rather than appending to "-10". */
  r=key_frame(character('7')); CHECK(r.editing);
  r=key_frame(key(PLATFORM_KEY_ENTER,0)); CHECK(r.changed&&!r.editing&&value==7); focus("drag");
  key_frame(key(PLATFORM_KEY_TAB,0)); focus("other");
  r=key_frame(key(PLATFORM_KEY_RIGHT,0)); CHECK(!r.changed&&value==7);
  CHECK(ui_context_destroy(c));
}
static void defaults_and_invalid(void) {
  UIContext *c=context();
  /* Default speed: (max-min)/400 per pixel, at most 1. */
  float unit=0; begin(NULL,0); ui_drag_float("unit",font,field_bounds,&unit,0,1,NULL); ui_end_frame();
  UIFrameInput f={.width=640,.height=480,.mouse_x=150,.mouse_y=112,.delta_time=.016f};
  float xs[]={150,150,153,253}; bool downs[]={false,true,true,true};
  for(int i=0;i<4;++i) { f.mouse_x=xs[i]; f.mouse_down=downs[i]; CHECK(ui_begin_frame_input(&f));
    ui_drag_float("unit",font,field_bounds,&unit,0,1,NULL); ui_end_frame(); }
  CHECK(near(unit,.25f));
  /* Decimals only change the idle text. */
  float shown=1.23456f; label_count=0;
  UIDragFloatOptions two={.decimals=2};
  begin(NULL,0); ui_drag_float("shown",font,field_bounds,&shown,0,10,&two); ui_end_frame();
  bool found=false; for(int i=0;i<label_count;++i) found|=!strcmp(label_trace[i],"1.23");
  CHECK(found&&shown==1.23456f);
  /* Property row: label and field. */
  float p=.5f; label_count=0; begin(NULL,0);
  UIPropertyLayout layout=ui_property_layout_begin(10,10,400,1);
  ui_property_drag_float(&layout,"prop",font,"Opacity",&p,0,1,NULL); ui_end_frame();
  found=false; for(int i=0;i<label_count;++i) found|=!strcmp(label_trace[i],"Opacity");
  CHECK(found&&ui_context_error(c).code==UI_ERROR_NONE);
  #define REJECTED(call) do { begin(NULL,0); UIDragResult r=(call); ui_end_frame(); \
    UIErrorInfo e=ui_context_error(c); CHECK(e.code==UI_ERROR_ARGUMENT&&e.operation==UI_OPERATION_DRAG_FLOAT); \
    CHECK(!r.changed&&!r.editing); ui_context_clear_error(c); } while(0)
  float v=0,nan_value=NAN; UIDragFloatOptions bad={.speed=-1,.decimals=-1};
  REJECTED(ui_drag_float("d",font,field_bounds,&v,1,0,NULL));
  REJECTED(ui_drag_float("d",font,field_bounds,&v,0,INFINITY,NULL));
  REJECTED(ui_drag_float("d",font,field_bounds,&nan_value,0,1,NULL));
  REJECTED(ui_drag_float("d",font,field_bounds,NULL,0,1,NULL));
  REJECTED(ui_drag_float("d",font,(UIRect){0,0,0,20},&v,0,1,NULL));
  REJECTED(ui_drag_float("d",font,field_bounds,&v,0,1,&bad));
  bad=(UIDragFloatOptions){.decimals=10}; REJECTED(ui_drag_float("d",font,field_bounds,&v,0,1,&bad));
  #undef REJECTED
  CHECK(ui_context_destroy(c));
}
int main(void) {
  dragging(); click_to_edit(); keyboard(); defaults_and_invalid();
  CHECK(clips==0);
  puts("UI drag float: PASS (threshold, drift-free drag, clamp, host speed, speed switch mid-drag, click to edit, Enter/Escape, typing replaces, keyboard steps and modifiers, defaults, decimals, property row, invalid input)");
  return 0;
}
