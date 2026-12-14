/* Real core with a deterministic renderer; CHECK remains active in release. */
#include "ui/ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"navigation:%d: %s\n",__LINE__,#x); exit(1); } } while(0)
static int clips, quads, ring_quads;
static bool reject_clip, expect_numeric_clip;
static int label_count;
static char label_trace[32][96];
static void quad(void *u,float x,float y,float w,float h,float r,float g,float b) { ++quads;
  UIColor accent=ui_get_theme().accent;
  if((w==2 || h==2) && r==accent.r && g==accent.g && b==accent.b) ++ring_quads;
}
static void alpha(void *u,float x,float y,float w,float h,float r,float g,float b,float a) { ++quads; }
static void text(void *u,Font *f,const char *s,float x,float y,float z,float r,float g,float b) {
  if(expect_numeric_clip) CHECK(clips>0);
  if(label_count<32) snprintf(label_trace[label_count++],96,"%s",s);
}
static void image(void *u,float x,float y,float w,float h,int slot,float a,float b,float c,float d) {}
static float measure(void *u,Font *f,const char *s,float z) { return strlen(s)*z*.5f; }
static float ascent(void *u,Font *f,float z) { return z; }
static bool push(void *u,float x,float y,float w,float h) { if(reject_clip) return false; ++clips; return true; }
static bool pop(void *u) { CHECK(clips>0); --clips; return true; }
static int depth(void *u) { return clips; }
static const UIRenderer renderer={.draw_quad=quad,.draw_quad_alpha=alpha,
  .draw_text_colored=text,.draw_textured_quad=image,.measure_text_width=measure,
  .font_ascent=ascent,.text_clip_push=push,.text_clip_pop=pop,.text_clip_depth=depth};
static Font *font=(Font *)1;
static InputKeyEvent key(int k,int mods) {
  return (InputKeyEvent){.kind=INPUT_KEY,.key=k,.action=PLATFORM_PRESS,.mods=mods};
}
static InputKeyEvent character(unsigned cp) { return (InputKeyEvent){.kind=INPUT_CHARACTER,.codepoint=cp}; }
static void begin(const InputKeyEvent *events,size_t count) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=-20,.mouse_y=-20,.delta_time=.016f,
                 .events=events,.event_count=count};
  CHECK(ui_begin_frame_input(&f));
}
static bool button(const char *id,float y,bool disabled) {
  UIButtonStyle style={.disabled=disabled};
  return ui_button_labeled(id,id,font,ANCHOR_TOP_LEFT,0,14,20,y,&style);
}
static void field(const char *id,float y,char *buffer) {
  ui_text_input(id,font,ANCHOR_TOP_LEFT,0,14,20,y,200,buffer,64,NULL);
}
static void focus(const char *id) { if(strcmp(ui_keyboard_focus_id(),id)) fprintf(stderr,"focus expected=%s actual=%s\n",id,ui_keyboard_focus_id()); CHECK(!strcmp(ui_keyboard_focus_id(),id)); }
static UIContext *context(void) {
  UIContext *c=ui_context_create(); CHECK(c&&ui_context_set_current(c));
  CHECK(ui_context_set_renderer(c,&renderer,NULL)); return c;
}
static void traversal(void) {
  UIContext *c=context(); bool checked=false; int clicks=0; char a[64]="",b[64]="";
  #define FORM() do { clicks+=button("first",20,false); button("disabled",50,true); \
    ui_checkbox("check","Check",font,20,90,14,&checked); field("a",120,a); field("b",160,b); } while(0)
  begin(NULL,0); FORM(); ui_end_frame(); focus("");
  InputKeyEvent e=key(PLATFORM_KEY_TAB,0);
  begin(&e,1); FORM(); ui_end_frame(); focus("first");
  CHECK(!e.consumed&&ui_has_keyboard_capture());
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); FORM(); ui_end_frame(); CHECK(clicks==1);
  e.action=PLATFORM_REPEAT; begin(&e,1); FORM(); ui_end_frame(); CHECK(clicks==1);
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); FORM(); ui_end_frame(); focus("check");
  e=key(PLATFORM_KEY_SPACE,0); begin(&e,1); FORM(); ui_end_frame(); CHECK(checked);
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); FORM(); ui_end_frame(); focus("a");
  InputKeyEvent burst[]={character(0xe8),key(PLATFORM_KEY_TAB,0),character(0x20ac)};
  begin(burst,3); FORM(); ui_end_frame(); focus("b"); CHECK(!strcmp(a,"è")&&!strcmp(b,"€"));
  InputKeyEvent reverse[]={character('!'),key(PLATFORM_KEY_TAB,PLATFORM_MOD_SHIFT),character('?')};
  begin(reverse,3); FORM(); ui_end_frame(); focus("a"); CHECK(!strcmp(a,"è?")&&!strcmp(b,"€!"));
  e=key(PLATFORM_KEY_ESCAPE,0); begin(&e,1); FORM(); ui_end_frame(); CHECK(!strcmp(a,"è"));
  e=key(PLATFORM_KEY_TAB,PLATFORM_MOD_SHIFT); begin(&e,1); FORM(); ui_end_frame(); focus("check");
  begin(NULL,0); button("first",20,false); field("a",120,a); field("b",160,b); ui_end_frame(); focus("a");
  e=key(PLATFORM_KEY_TAB,PLATFORM_MOD_SHIFT); begin(&e,1); FORM(); ui_end_frame(); focus("first");
  begin(NULL,0); button("first",20,true); field("a",120,a); field("b",160,b); ui_end_frame(); focus("a");
  UIFrameInput lost={.width=640,.height=480,.focus_lost=true};
  CHECK(ui_begin_frame_input(&lost)); FORM(); ui_end_frame(); focus(""); CHECK(!ui_has_keyboard_capture());
  CHECK(ui_context_destroy(c));
  #undef FORM
}
static void choices(void) {
  UIContext *c=context(); float value=.5f; int selected=0;
  const char *options[]={"one","two","three"};
  #define CHOICES() do { ui_slider("slider",font,ANCHOR_TOP_LEFT,10,1,0,0,200,&value,0,1,NULL,NULL); \
    ui_dropdown("choice",font,ANCHOR_TOP_LEFT,0,14,20,100,200,options,3,&selected,NULL,NULL); } while(0)
  begin(NULL,0); CHOICES(); ui_end_frame();
  InputKeyEvent e=key(PLATFORM_KEY_TAB,0); begin(&e,1); CHOICES(); ui_end_frame(); focus("slider");
  e=key(PLATFORM_KEY_RIGHT,0); begin(&e,1); CHOICES(); ui_end_frame(); CHECK(value>.5f);
  e=key(PLATFORM_KEY_END,0); begin(&e,1); CHOICES(); ui_end_frame(); CHECK(value==1);
  InputKeyEvent tabs[]={key(PLATFORM_KEY_TAB,0),key(PLATFORM_KEY_TAB,0)};
  begin(tabs,2); CHOICES(); ui_end_frame(); focus("choice");
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); CHOICES(); ui_end_frame(); CHECK(ui_dropdown_is_open("choice"));
  e=key(PLATFORM_KEY_DOWN,0); begin(&e,1); CHOICES(); ui_end_frame(); CHECK(selected==0);
  e=key(PLATFORM_KEY_ESCAPE,0); begin(&e,1); CHOICES(); ui_end_frame(); CHECK(!ui_dropdown_is_open("choice")&&selected==0);
  InputKeyEvent pick[]={key(PLATFORM_KEY_ENTER,0),key(PLATFORM_KEY_END,0),key(PLATFORM_KEY_ENTER,0)};
  begin(pick,3); CHOICES(); ui_end_frame(); CHECK(selected==2&&!ui_dropdown_is_open("choice"));
  CHECK(ui_context_destroy(c));
  #undef CHOICES
}
static void modals(void) {
  UIContext *c=context(); bool open=false; char buffer[64]="original"; int background=0;
  #define MODAL() do { if(button("open",20,false)) open=true; background+=button("background",60,false); \
    if(open) { float x,y,w,h; if(ui_modal_begin("dialog","Dialog",font,400,240,&open,&x,&y,&w,&h)) { \
      field("edit",y,buffer); if(button("close",y+50,false)) open=false; } ui_modal_end("dialog",open); } } while(0)
  begin(NULL,0); MODAL(); ui_end_frame();
  InputKeyEvent e=key(PLATFORM_KEY_TAB,0); begin(&e,1); MODAL(); ui_end_frame(); focus("open");
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); MODAL(); ui_end_frame(); CHECK(open); focus("dialog_modal_close");
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); MODAL(); ui_end_frame(); focus("edit");
  e=character('!'); begin(&e,1); MODAL(); ui_end_frame(); CHECK(!strcmp(buffer,"original!"));
  e=key(PLATFORM_KEY_ESCAPE,0); begin(&e,1); MODAL(); ui_end_frame(); CHECK(!open&&!strcmp(buffer,"original!"));
  UIInputDiagnostics diagnostics; CHECK(ui_get_input_diagnostics(&diagnostics));
  CHECK(diagnostics.escape_consumed); focus("open");
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); MODAL(); ui_end_frame(); CHECK(open);
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); MODAL(); ui_end_frame(); focus("edit");
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); MODAL(); ui_end_frame(); focus("close");
  begin(&e,1); MODAL(); ui_end_frame(); focus("dialog_modal_close");
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); MODAL(); ui_end_frame(); CHECK(!open&&!background); focus("open");
  begin(&e,1); MODAL(); ui_end_frame(); CHECK(open);
  open=false; begin(NULL,0); MODAL(); ui_end_frame(); focus("open");
  CHECK(ui_context_destroy(c));
  #undef MODAL
}
static void scrolling(void) {
  UIContext *c=context();
  #define SCROLL() do { UIScrollScope scroll=ui_scroll_begin("scroll",(UIRect){10,10,300,80},1); \
    for(int n=0;n<8;++n) { char id[16]; snprintf(id,sizeof(id),"row%d",n); button(id,scroll.layout.cursor_y,false); scroll.layout.cursor_y+=40; } \
    ui_scroll_end(&scroll); } while(0)
  begin(NULL,0); SCROLL(); ui_end_frame();
  InputKeyEvent e=key(PLATFORM_KEY_TAB,PLATFORM_MOD_SHIFT);
  begin(&e,1); SCROLL(); ui_end_frame(); focus("row7");
  UIScrollDiagnostics d; CHECK(ui_scroll_get_diagnostics("scroll",&d)); CHECK(d.offset>0);
  UIContext *other=context(); begin(NULL,0); button("other",20,false); ui_end_frame(); focus("");
  CHECK(ui_context_destroy(other)&&ui_context_set_current(c)); focus("row7");
  CHECK(ui_context_destroy(c));
  #undef SCROLL
}
/* Scroll state is a bounded cache (MAX_UI_SCROLL_SCOPES = 32): a session that
 * visits more distinct areas than that keeps scrolling in every area it shows.
 * Least recent areas are recycled, never one already used in this frame; more
 * than 32 areas in one frame report UI_ERROR_LIMIT/UI_OPERATION_SCROLL. */
static void scroll_area(const char *id) {
  UIScrollScope scroll=ui_scroll_begin(id,(UIRect){10,10,300,80},1);
  for(int n=0;n<8;++n) { char row[48]; snprintf(row,sizeof(row),"%s-row%d",id,n); button(row,scroll.layout.cursor_y,false); scroll.layout.cursor_y+=40; }
  ui_scroll_end(&scroll);
}
static void wheel_frame(const char *id) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=50,.mouse_y=40,.delta_time=.016f,.scroll_delta=-1};
  CHECK(ui_begin_frame_input(&f)); scroll_area(id); ui_end_frame();
}
static float scroll_offset(const char *id) {
  UIScrollDiagnostics d; CHECK(ui_scroll_get_diagnostics(id,&d)); return d.offset;
}
static void scroll_capacity(void) {
  UIContext *c=context(); char id[32];
  /* 40 areas, one after the other: every one scrolls (before: from the 33rd on, none did). */
  for(int i=0;i<40;++i) {
    snprintf(id,sizeof(id),"area%d",i);
    begin(NULL,0); scroll_area(id); ui_end_frame();   /* first frame measures the content */
    wheel_frame(id); CHECK(scroll_offset(id)>0);
  }
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  /* The 8 least recent areas were recycled; the last 32 keep their offsets. */
  UIScrollDiagnostics d;
  for(int i=0;i<40;++i) { snprintf(id,sizeof(id),"area%d",i); CHECK(ui_scroll_get_diagnostics(id,&d)==(i>=8)); if(i>=8) CHECK(d.offset>0); }
  /* A recycled area comes back as a new one: offset 0, and it scrolls again. */
  begin(NULL,0); scroll_area("area0"); ui_end_frame(); CHECK(scroll_offset("area0")==0);
  wheel_frame("area0"); CHECK(scroll_offset("area0")>0);
  CHECK(!ui_scroll_get_diagnostics("area8",&d));   /* area8 was the least recent one */
  /* 33 areas in the same frame: none of the 32 already used is taken; the 33rd
   * has no state (does not scroll) and the limit is reported. */
  begin(NULL,0);
  for(int i=0;i<33;++i) { snprintf(id,sizeof(id),"frame%d",i); scroll_area(id); }
  ui_end_frame();
  UIErrorInfo error=ui_context_error(c);
  CHECK(error.code==UI_ERROR_LIMIT&&error.operation==UI_OPERATION_SCROLL&&!strcmp(error.widget_id,"frame32"));
  for(int i=0;i<32;++i) { snprintf(id,sizeof(id),"frame%d",i); CHECK(ui_scroll_get_diagnostics(id,&d)); }
  CHECK(!ui_scroll_get_diagnostics("frame32",&d));
  ui_context_clear_error(c);
  begin(NULL,0); scroll_area("frame32"); ui_end_frame();   /* next frame: recycled normally */
  wheel_frame("frame32"); CHECK(scroll_offset("frame32")>0&&ui_context_error(c).code==UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
  /* Keyboard reveal across a recycle: the previous frame's focused widget
   * belonged to the area whose state is taken over. The new area starts at
   * offset 0 and is not moved. (Behavioural check only: a recycled state also
   * starts with no content height, so the stale reference could not move it
   * today; the core drops that reference anyway so it never dangles.) */
  c=context();
  begin(NULL,0); for(int i=0;i<32;++i) { snprintf(id,sizeof(id),"kb%d",i); scroll_area(id); } ui_end_frame();
  InputKeyEvent e=key(PLATFORM_KEY_TAB,PLATFORM_MOD_SHIFT);
  begin(&e,1); for(int i=0;i<32;++i) { snprintf(id,sizeof(id),"kb%d",i); scroll_area(id); } ui_end_frame();
  focus("kb31-row7"); CHECK(scroll_offset("kb31")>0);
  /* kb31 disappears; "fresh" is submitted last, so kb31's state is the only one free. */
  begin(NULL,0); for(int i=0;i<31;++i) { snprintf(id,sizeof(id),"kb%d",i); scroll_area(id); } scroll_area("fresh"); ui_end_frame();
  CHECK(!ui_scroll_get_diagnostics("kb31",&d)&&scroll_offset("fresh")==0);
  CHECK(ui_context_destroy(c));
}
/* Collapsible-header state is a bounded cache (MAX_UI_PANELS = 64): a session
 * that shows more distinct headers than that can still collapse every header it
 * shows (before: from the 65th distinct id on, a click did nothing). */
static bool header_frame(const char *id,bool down) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=30,.mouse_y=30,.mouse_down=down,.delta_time=.016f};
  CHECK(ui_begin_frame_input(&f)); bool expanded=ui_collapsible_header(id,id,font,20,20,200,14); ui_end_frame();
  return expanded;
}
static void header_capacity(void) {
  UIContext *c=context(); char id[32];
  /* 70 headers, one after the other: each one collapses with a click. */
  for(int i=0;i<70;++i) {
    snprintf(id,sizeof(id),"header%d",i);
    CHECK(header_frame(id,false)); header_frame(id,true); header_frame(id,false);
    CHECK(!header_frame(id,false));
  }
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  /* The last 64 are still collapsed, all checked in one frame. */
  begin(NULL,0);
  for(int i=6;i<70;++i) { snprintf(id,sizeof(id),"header%d",i); CHECK(!ui_collapsible_header(id,id,font,20,20,200,14)); }
  ui_end_frame(); CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  /* The 6 least recent were recycled: header0 comes back expanded and collapses again. */
  CHECK(header_frame("header0",false)); header_frame("header0",true); header_frame("header0",false);
  CHECK(!header_frame("header0",false));
  /* 65 headers in the same frame: the 65th has no state (expanded, cannot
   * collapse) and the limit is reported; none of the 64 already used is taken. */
  begin(NULL,0);
  for(int i=0;i<65;++i) { snprintf(id,sizeof(id),"same%d",i); CHECK(ui_collapsible_header(id,id,font,20,20+i,200,14)); }
  ui_end_frame();
  UIErrorInfo error=ui_context_error(c);
  CHECK(error.code==UI_ERROR_LIMIT&&error.operation==UI_OPERATION_COLLAPSIBLE_HEADER&&!strcmp(error.widget_id,"same64"));
  ui_context_clear_error(c);
  /* Next frame, on its own: recycled normally, collapses. */
  CHECK(header_frame("same64",false)); header_frame("same64",true); header_frame("same64",false);
  CHECK(!header_frame("same64",false)&&ui_context_error(c).code==UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
}
/* Modal open-state is a bounded cache (MAX_UI_MODALS = 16): a session that
 * opens more distinct modal ids than that still gets a working modal for each
 * (before: from the 17th id on the dialog had no state, so it did not own the
 * pointer and the widgets behind it stayed clickable). */
static bool modal_frame(const char *id,bool *open,bool down,int *behind) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=30,.mouse_y=30,.mouse_down=down,.delta_time=.016f};
  CHECK(ui_begin_frame_input(&f)); *behind+=button("behind",20,false);
  bool shown=false; float x,y,w,h;
  if(*open) { shown=ui_modal_begin(id,id,font,300,200,open,&x,&y,&w,&h); ui_modal_end(id,*open); }
  ui_end_frame(); return shown;
}
static const char *active_modal(void) {
  UIInputDiagnostics d; CHECK(ui_get_input_diagnostics(&d)); return d.active_modal_id?d.active_modal_id:"";
}
static void modal_capacity(void) {
  UIContext *c=context(); char id[32]; int behind=0;
  for(int i=0;i<20;++i) {
    snprintf(id,sizeof(id),"dialog%d",i); bool open=true;
    CHECK(modal_frame(id,&open,false,&behind)&&!strcmp(active_modal(),id));
    /* A click on the widget behind the open dialog does not reach it. */
    modal_frame(id,&open,true,&behind); modal_frame(id,&open,false,&behind);
    CHECK(behind==0);
    open=false; modal_frame(id,&open,false,&behind);
    CHECK(!strcmp(active_modal(),""));
  }
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  /* A recycled slot opened on top of a dialog still open is the active one. */
  bool outer=true,inner=false; float x,y,w,h;
  for(int frame=0;frame<3;++frame) {
    inner=frame>0; begin(NULL,0);
    if(ui_modal_begin("dialog19","outer",font,400,300,&outer,&x,&y,&w,&h)) {
      if(inner) { ui_modal_begin("dialog0","inner",font,200,100,&inner,&x,&y,&w,&h); ui_modal_end("dialog0",inner); }
    }
    ui_modal_end("dialog19",outer); ui_end_frame();
    CHECK(!strcmp(active_modal(),inner?"dialog0":"dialog19"));
  }
  /* The background is reachable again once both are closed. */
  outer=false; begin(NULL,0); ui_modal_begin("dialog19","outer",font,400,300,&outer,&x,&y,&w,&h); ui_modal_end("dialog19",outer); ui_end_frame();
  CHECK(!strcmp(active_modal(),""));
  bool open=false; modal_frame("x",&open,true,&behind); modal_frame("x",&open,false,&behind); CHECK(behind==1);
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  /* 17 nested dialogs open at once: the 17th has no state and the limit is
   * reported; none of the 16 open ones is taken from under it. */
  bool stack[17]; for(int i=0;i<17;++i) stack[i]=true;
  for(int frame=0;frame<2;++frame) {
    begin(NULL,0); int depth=0;
    for(;depth<17;++depth) { snprintf(id,sizeof(id),"stack%d",depth); if(!ui_modal_begin(id,id,font,300,200,&stack[depth],&x,&y,&w,&h)) break; }
    for(int i=depth<17?depth:16;i>=0;--i) { snprintf(id,sizeof(id),"stack%d",i); ui_modal_end(id,stack[i]); }
    ui_end_frame(); CHECK(!strcmp(active_modal(),"stack15"));
  }
  UIErrorInfo error=ui_context_error(c);
  CHECK(error.code==UI_ERROR_LIMIT&&error.operation==UI_OPERATION_MODAL&&!strcmp(error.widget_id,"stack16"));
  CHECK(ui_context_destroy(c));
}
/* Slider, numeric-field and section state are bounded caches like the others:
 * more live ids than the capacity in one frame report UI_ERROR_LIMIT to the
 * host with their own operation (before: sliders only logged, sections only
 * logged, numeric fields neither; the extra slider or field was not drawn). */
static void limit_error(UIErrorOperation operation,const char *widget_id) {
  UIErrorInfo error=ui_context_error(ui_context_get_current());
  if(error.code!=UI_ERROR_LIMIT||error.operation!=operation||strcmp(error.widget_id,widget_id))
    fprintf(stderr,"limit expected=%d/%s actual=%d/%d/%s\n",operation,widget_id,error.code,error.operation,error.widget_id);
  CHECK(error.code==UI_ERROR_LIMIT&&error.operation==operation&&!strcmp(error.widget_id,widget_id));
  ui_context_clear_error(ui_context_get_current());
}
static void state_limits(void) {
  UIContext *c=context(); char id[32]; float value=.5f;
  begin(NULL,0);
  for(int i=0;i<65;++i) { snprintf(id,sizeof(id),"slider%d",i); ui_slider(id,font,ANCHOR_TOP_LEFT,0,1,20,20,200,&value,0,1,NULL,NULL); }
  ui_end_frame(); limit_error(UI_OPERATION_SLIDER,"slider64");
  begin(NULL,0);
  for(int i=0;i<97;++i) { snprintf(id,sizeof(id),"number%d",i); ui_float_field(id,font,20,20,200,20,14,&value,0,1); }
  ui_end_frame(); limit_error(UI_OPERATION_FLOAT_FIELD,"number96");
  begin(NULL,0); UILayout layout=ui_layout_begin((UIRect){10,10,600,460},1);
  for(int i=0;i<65;++i) { snprintf(id,sizeof(id),"section%d",i); UISection section=ui_section_begin(&layout,id,id,font); ui_section_end(&section); }
  ui_end_frame(); limit_error(UI_OPERATION_SECTION,"section64");
  /* Next frame, under the limit again: each id gets a recycled state, no error. */
  begin(NULL,0);
  ui_slider("slider64",font,ANCHOR_TOP_LEFT,0,1,20,20,200,&value,0,1,NULL,NULL);
  ui_float_field("number96",font,20,20,200,20,14,&value,0,1);
  layout=ui_layout_begin((UIRect){10,10,600,460},1); UISection section=ui_section_begin(&layout,"section64","section64",font); ui_section_end(&section);
  ui_end_frame(); CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
}
/* Guard for every per-id state table: a long session that uses more distinct
 * ids than the capacity, one per frame, must never run out of state. Each
 * table reports UI_ERROR_LIMIT when it has no state to give, so an
 * append-only table (the bug fixed one table at a time) fails here at the
 * first id past its capacity. A new widget with per-id state belongs in this
 * list. Submenu declarations are covered by ui_menu_storage_test. */
static void use_button(const char *id) { button(id,20,false); }
static void use_checkbox(const char *id) { bool v=false; ui_checkbox(id,id,font,20,20,14,&v); }
static void use_text_input(const char *id) { char b[64]=""; field(id,20,b); }
static void use_dropdown(const char *id) {
  const char *options[]={"A","B"}; int selected=0;
  ui_dropdown(id,font,ANCHOR_TOP_LEFT,0,14,20,20,200,options,2,&selected,NULL,NULL);
}
static void use_float_field(const char *id) { float v=.5f; ui_float_field(id,font,20,20,200,20,14,&v,0,1); }
static void use_slider(const char *id) { float v=.5f; ui_slider(id,font,ANCHOR_TOP_LEFT,0,1,20,20,200,&v,0,1,NULL,NULL); }
static void use_section(const char *id) {
  UILayout layout=ui_layout_begin((UIRect){10,10,600,460},1);
  UISection section=ui_section_begin(&layout,id,id,font); ui_section_end(&section);
}
static void use_scroll(const char *id) { UIScrollScope scroll=ui_scroll_begin(id,(UIRect){10,10,300,80},1); ui_scroll_end(&scroll); }
static void use_header(const char *id) { ui_collapsible_header(id,id,font,20,20,200,14); }
static void use_modal(const char *id) {
  bool open=true; float x,y,w,h;
  ui_modal_begin(id,id,font,300,200,&open,&x,&y,&w,&h); ui_modal_end(id,open);
}
static void state_recycling(void) {
  static const struct { const char *name; void (*use)(const char *); int capacity; } tables[]={
    {"button",use_button,512},{"checkbox",use_checkbox,512},{"text",use_text_input,32},
    {"dropdown",use_dropdown,32},{"number",use_float_field,96},{"slider",use_slider,64},
    {"section",use_section,64},{"scroll",use_scroll,32},{"header",use_header,64},{"modal",use_modal,16}};
  for(size_t t=0;t<sizeof(tables)/sizeof(tables[0]);++t) {
    UIContext *c=context(); char id[48];
    for(int i=0;i<tables[t].capacity*2+8;++i) {
      snprintf(id,sizeof(id),"%s%d",tables[t].name,i);
      begin(NULL,0); tables[t].use(id); ui_end_frame();
      UIErrorInfo error=ui_context_error(c);
      if(error.code!=UI_ERROR_NONE) fprintf(stderr,"state recycling: %s ran out of state at '%s'\n",tables[t].name,error.widget_id);
      CHECK(error.code==UI_ERROR_NONE);
    }
    CHECK(ui_context_destroy(c));
  }
}
static void nested_modals(void) {
  UIContext *c=context(); bool outer=false,inner=false; float x,y,w,h;
  #define NESTED() do { if(button("launch",20,false)) outer=true; \
    if(outer) { if(ui_modal_begin("outer","Outer",font,500,350,&outer,&x,&y,&w,&h)) { \
      if(button("inner-launch",y,false)) inner=true; \
      if(inner) { if(ui_modal_begin("inner","Inner",font,300,200,&inner,&x,&y,&w,&h)) button("inner-action",y,false); \
        ui_modal_end("inner",inner); } } ui_modal_end("outer",outer); } } while(0)
  begin(NULL,0); NESTED(); ui_end_frame();
  InputKeyEvent e=key(PLATFORM_KEY_TAB,0); begin(&e,1); NESTED(); ui_end_frame();
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); NESTED(); ui_end_frame(); focus("outer_modal_close");
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); NESTED(); ui_end_frame(); focus("inner-launch");
  e=key(PLATFORM_KEY_ENTER,0); begin(&e,1); NESTED(); ui_end_frame(); focus("inner_modal_close");
  e=key(PLATFORM_KEY_TAB,0); begin(&e,1); NESTED(); ui_end_frame(); focus("inner-action");
  begin(&e,1); NESTED(); ui_end_frame(); focus("inner_modal_close");
  e=key(PLATFORM_KEY_ESCAPE,0); begin(&e,1); NESTED(); ui_end_frame();
  CHECK(outer&&!inner); focus("inner-launch");
  begin(&e,1); NESTED(); ui_end_frame(); CHECK(!outer); focus("launch");
  CHECK(ui_context_destroy(c));
  #undef NESTED
}
static void label_policy(void) {
  UIContext *a=context(); char output[96];
  const char *labels[]={"3D","FX","Nuovo layer","NUOVO LAYER","Caffè €"};
  begin(NULL,0); label_count=0;
  for(int i=0;i<5;++i) {
    ui_humanize_label(labels[i],output,sizeof(output)); CHECK(!strcmp(output,labels[i]));
    char id[32]; snprintf(id,sizeof(id),"label%d",i);
    ui_button_labeled(id,labels[i],font,ANCHOR_TOP_LEFT,0,14,20,20+i*40,NULL);
  }
  CHECK(label_count==5);
  for(int i=0;i<5;++i) CHECK(!strcmp(label_trace[i],labels[i]));
  ui_end_frame();
  ui_set_sentence_case(true);
  ui_humanize_label("NUOVO LAYER",output,sizeof(output)); CHECK(!strcmp(output,"Nuovo layer"));
  ui_humanize_label("Nuovo layer",output,sizeof(output)); CHECK(!strcmp(output,"Nuovo layer"));
  ui_humanize_label("FX (px)",output,sizeof(output)); CHECK(!strcmp(output,"Fx (px)"));
  ui_humanize_label("3D",output,sizeof(output)); CHECK(!strcmp(output,"3D"));
  char small[3]; ui_humanize_label("A€",small,sizeof(small)); CHECK(!strcmp(small,"A"));
  static const char *const acronyms[]={"FX","VFX","GLB","FPS","HUD","UI","NPC","3D"};
  CHECK(ui_set_sentence_case_exceptions(acronyms,sizeof(acronyms)/sizeof(acronyms[0])));
  const char *inputs[]={"FX", "FX ATTIVO", "MOSTRA FX/VFX, GLB: FPS HUD UI NPC",
                        "EFFETTO AFX FX2 FX_TEST FX", "VISTA 3D", "FX (px)",
                        "FX già scritto", "ÉFX FXÉ FX"};
  const char *expected[]={"FX", "FX attivo", "Mostra FX/VFX, GLB: FPS HUD UI NPC",
                          "Effetto afx fx2 fx_test FX", "Vista 3D", "FX (px)",
                          "FX già scritto", "ÉFx fxÉ FX"};
  begin(NULL,0); label_count=0;
  for(size_t i=0;i<sizeof(inputs)/sizeof(inputs[0]);++i) {
    ui_humanize_label(inputs[i],output,sizeof(output)); CHECK(!strcmp(output,expected[i]));
    char id[32]; snprintf(id,sizeof(id),"acronym%zu",i);
    ui_button_labeled(id,inputs[i],font,ANCHOR_TOP_LEFT,0,14,20,20+i*40,NULL);
  }
  CHECK(label_count==8);
  for(int i=0;i<8;++i) CHECK(!strcmp(label_trace[i],expected[i]));
  ui_end_frame();
  char clipped[9]; ui_humanize_label("MOSTRA FX2",clipped,sizeof(clipped)); CHECK(!strcmp(clipped,"Mostra f"));
  ui_humanize_label("MOSTRA FX",clipped,sizeof(clipped)); CHECK(!strcmp(clipped,"Mostra F"));
  strcpy(output,"MOSTRA FX"); ui_humanize_label(output,output,sizeof(output)); CHECK(!strcmp(output,"Mostra FX"));
  const char *bad_empty[]={""}, *bad_null[]={NULL}, *bad_phrase[]={"FX VFX"};
  CHECK(!ui_set_sentence_case_exceptions(NULL,1));
  CHECK(!ui_set_sentence_case_exceptions(bad_empty,1));
  CHECK(!ui_set_sentence_case_exceptions(bad_null,1));
  CHECK(!ui_set_sentence_case_exceptions(bad_phrase,1));
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"FX"));
  CHECK(ui_set_sentence_case_exceptions(NULL,0));
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"Fx"));
  static const char *const lowercase[]={"fx"};
  CHECK(ui_set_sentence_case_exceptions(lowercase,1));
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"Fx"));
  CHECK(ui_set_sentence_case_exceptions(acronyms,8));
  UIContext *b=context();
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"FX"));
  ui_set_sentence_case(true);
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"Fx"));
  CHECK(ui_context_set_current(a));
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"FX"));
  CHECK(ui_context_reset(a));
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"FX"));
  ui_set_sentence_case(true);
  ui_humanize_label("FX",output,sizeof(output)); CHECK(!strcmp(output,"Fx"));
  CHECK(ui_context_destroy(a)&&ui_context_set_current(b)&&ui_context_destroy(b));
}
static void modality_frame(bool *open,const UIFrameInput *input) {
  ring_quads=0; CHECK(ui_begin_frame_input(input));
  if(button("launch",20,false)) *open=true;
  if(*open) {
    float x,y,w,h;
    if(ui_modal_begin("mode","Rename",font,400,240,open,&x,&y,&w,&h))
      button("action",y,false);
    ui_modal_end("mode",*open);
  }
  ui_end_frame();
}
static void input_modality(void) {
  UIContext *c=context(); bool open=false;
  UIFrameInput f={.width=640,.height=480,.mouse_x=30,.mouse_y=30,.delta_time=.016f};
  modality_frame(&open,&f); CHECK(!open&&!ring_quads);
  f.mouse_down=true; modality_frame(&open,&f); CHECK(!open&&!ring_quads);
  f.mouse_down=false; modality_frame(&open,&f); CHECK(open&&!ring_quads); focus("mode_modal_close");
  InputKeyEvent e=key(PLATFORM_KEY_TAB,0); f.events=&e; f.event_count=1;
  modality_frame(&open,&f); CHECK(open&&ring_quads==4); focus("action");
  f.events=NULL; f.event_count=0; f.mouse_x=31;
  modality_frame(&open,&f); CHECK(open&&!ring_quads); focus("action");
  e=key(PLATFORM_KEY_TAB,0); f.events=&e; f.event_count=1;
  modality_frame(&open,&f); CHECK(ring_quads==4); focus("mode_modal_close");
  e=key(PLATFORM_KEY_ESCAPE,0); modality_frame(&open,&f); CHECK(!open); focus("launch");
  f.events=NULL; f.event_count=0;
  modality_frame(&open,&f); CHECK(ring_quads==4);
  /* A pointer-opened modal must not show rings on programmatic text focus. */
  f.mouse_x=32; modality_frame(&open,&f); CHECK(!ring_quads);
  ring_quads=0; CHECK(ui_begin_frame_input(&f)); ui_text_input_focus("auto");
  char buffer[64]=""; field("auto",100,buffer); ui_end_frame();
  CHECK(ui_text_input_is_focused("auto")&&!ring_quads);
  open=true; modality_frame(&open,&f); CHECK(open&&!ring_quads);
  UITheme theme=ui_get_theme();
  f.mouse_x=120+400-theme.compact_button_height*.5f-theme.row_spacing;
  f.mouse_y=120+(theme.panel_header_height+theme.row_spacing)*.5f;
  f.mouse_down=true; modality_frame(&open,&f); CHECK(open&&!ring_quads);
  f.mouse_down=false; modality_frame(&open,&f); CHECK(!open&&!ring_quads); focus("launch");
  modality_frame(&open,&f); CHECK(!ring_quads);
  CHECK(ui_context_destroy(c));
}
static void editor_modal_frame(int kind,bool *open,char *buffer,float *number,bool *revealed,const InputKeyEvent *event) {
  begin(event,event?1:0);
  CHECK(!button("background",20,false));
  float x,y,w,h;
  if(ui_modal_begin("editor-dialog","Edit",font,400,240,open,&x,&y,&w,&h)) {
    if(kind==0) ui_text_input("modal-edit",font,ANCHOR_TOP_LEFT,0,14,x,y,200,buffer,64,NULL);
    else if(kind==1) ui_float_field("modal-number",font,x,y,200,30,14,number,0,100);
    else {
      UIPropertyLayout layout=ui_property_layout_begin(x,y,w,1);
      ui_property_password(&layout,"secret",font,"Password",buffer,64,revealed);
    }
  }
  ui_modal_end("editor-dialog",*open); ui_end_frame();
}
static void editors_cancel_dialog(void) {
  for(int kind=0;kind<3;++kind) {
    UIContext *c=context(); bool open=true,revealed=false; char buffer[64]="draft"; float number=1;
    editor_modal_frame(kind,&open,buffer,&number,&revealed,NULL);
    InputKeyEvent event=key(PLATFORM_KEY_TAB,0);
    editor_modal_frame(kind,&open,buffer,&number,&revealed,&event);
    focus(kind==0?"modal-edit":kind==1?"modal-number":"secret/text");
    event=character('9'); editor_modal_frame(kind,&open,buffer,&number,&revealed,&event);
    if(kind!=1) CHECK(!strcmp(buffer,"draft9")); else CHECK(number==1);
    event=key(PLATFORM_KEY_ESCAPE,0);
    editor_modal_frame(kind,&open,buffer,&number,&revealed,&event);
    UIInputDiagnostics d; CHECK(ui_get_input_diagnostics(&d));
    CHECK(!open&&d.escape_consumed&&!event.consumed&&!ui_any_text_input_focused());
    CHECK(number==1); /* Uncommitted numeric text is never applied. */
    CHECK(ui_context_destroy(c));
  }
}
static void capture_form(int kind, float *number, char *buffer) {
  if(kind==0) button("capture-button",20,false);
  else if(kind==1) field("capture-text",20,buffer);
  else ui_float_field("capture-number",font,20,20,100,30,14,number,-100,100);
}
static void capture_frame(int kind,float *number,char *buffer, bool down,
                          const InputKeyEvent *events,size_t count) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=30,.mouse_y=30,
                 .mouse_down=down,.delta_time=.016f,.events=events,.event_count=count};
  CHECK(ui_begin_frame_input(&f)); capture_form(kind,number,buffer); ui_end_frame();
}
static void capture_release(void) {
  for(int kind=0;kind<3;++kind) for(int escape=0;escape<2;++escape) {
    UIContext *c=context(); float number=2.2f; char buffer[64]="text";
    capture_frame(kind,&number,buffer,false,NULL,0);
    capture_frame(kind,&number,buffer,true,NULL,0);
    capture_frame(kind,&number,buffer,false,NULL,0);
    CHECK(ui_has_keyboard_capture()==(kind!=0));
    CHECK(!ui_has_pointer_capture());
    if(kind) {
      InputKeyEvent end=key(escape?PLATFORM_KEY_ESCAPE:PLATFORM_KEY_ENTER,0);
      capture_frame(kind,&number,buffer,false,&end,1);
      CHECK(!ui_has_input_capture());
      focus(kind==1?"capture-text":"capture-number");
    }
    InputKeyEvent shortcut[]={key(PLATFORM_KEY_G,0),character('g')};
    capture_frame(kind,&number,buffer,false,shortcut,2);
    UIInputDiagnostics d; CHECK(ui_get_input_diagnostics(&d));
    CHECK(!d.keyboard_capture&&!d.focused_widget_id&&!ui_has_input_capture());
    CHECK(number==2.2f&&!strcmp(buffer,"text"));
    capture_frame(kind,&number,buffer,false,NULL,0); CHECK(!ui_has_keyboard_capture());
    if(kind) {
      /* Enter explicitly resumes editing, while Tab can resume traversal. */
      InputKeyEvent enter=key(PLATFORM_KEY_ENTER,0);
      capture_frame(kind,&number,buffer,false,&enter,1); CHECK(ui_has_keyboard_capture());
      capture_frame(kind,&number,buffer,false,&enter,1); CHECK(!ui_has_keyboard_capture());
      InputKeyEvent tab=key(PLATFORM_KEY_TAB,0);
      capture_frame(kind,&number,buffer,false,&tab,1); CHECK(ui_has_keyboard_capture());
      capture_frame(kind,&number,buffer,false,&enter,1); CHECK(!ui_has_keyboard_capture());
      capture_frame(kind,&number,buffer,false,shortcut,2); CHECK(!ui_has_keyboard_capture());
      if(kind==2) {
        capture_frame(kind,&number,buffer,false,&enter,1); CHECK(ui_has_keyboard_capture());
        InputKeyEvent invalid[]={key(PLATFORM_KEY_A,PLATFORM_MOD_CONTROL),key(PLATFORM_KEY_ENTER,0)};
        capture_frame(kind,&number,buffer,false,invalid,2); CHECK(ui_has_keyboard_capture());
        InputKeyEvent exponent[]={character('1'),character('e'),character('+'),character('1'),key(PLATFORM_KEY_ENTER,0)};
        capture_frame(kind,&number,buffer,false,exponent,5);
        CHECK(number==10&&!ui_has_keyboard_capture());
      }
    }
    CHECK(ui_context_destroy(c));
  }
}
static void numeric_presentation(void) {
  UIContext *c=context();
  float values[]={2.2f,-2.2f,100,1.2345678f,1e20f,1e-20f,-0.0f};
  for(size_t i=0;i<sizeof(values)/sizeof(values[0]);++i) {
    begin(NULL,0); label_count=0; expect_numeric_clip=true;
    float original=values[i];
    ui_float_field("presentation",font,20,20,30,30,14,&values[i],-1e30f,1e30f);
    expect_numeric_clip=false;
    CHECK(label_count==1&&clips==0);
    CHECK(strtof(label_trace[0],NULL)==original&&values[i]==original);
    if(i==0) CHECK(!strcmp(label_trace[0],"2.2"));
    if(i==2) CHECK(!strcmp(label_trace[0],"100"));
    if(i==6) CHECK(signbit(strtof(label_trace[0],NULL)));
    ui_end_frame();
  }
  begin(NULL,0); label_count=0; reject_clip=true;
  ui_float_field("presentation",font,20,20,30,30,14,&values[0],-100,100);
  reject_clip=false; CHECK(!label_count&&clips==0); ui_end_frame();
  CHECK(ui_context_destroy(c));
}
int main(void) {
  capture_release(); numeric_presentation(); traversal(); choices(); modals(); nested_modals(); scrolling(); scroll_capacity(); header_capacity(); modal_capacity(); state_limits(); state_recycling(); label_policy(); input_modality(); editors_cancel_dialog();
  CHECK(clips==0&&quads>0);
  puts("UI navigation: PASS (ordered UTF-8/Tab, reverse traversal, disabled/removed widgets, activation, modal one-Esc/editors, keyboard-only rings, label policy, choices, scroll, scroll capacity, header capacity, modal capacity, state limits, state recycling, contexts)");
  return 0;
}
