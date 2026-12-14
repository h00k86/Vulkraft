/* ui_table over the deterministic navigation renderer fixture. */
#define main navigation_suite_main
#include "ui_navigation_test.c"
#undef main

static int cell_calls, max_row_seen;
static const char *cell(void *user,int row,int column,char *scratch,size_t size) {
  ++cell_calls; if(row>max_row_seen) max_row_seen=row;
  if(column==0) { snprintf(scratch,size,"item %d",row); return scratch; }
  return column==1?"static":NULL;
}
static UITableColumn columns[3];
static UITableSort sort;
static int selected;
static const UIRect bounds={20,20,400,200};
static UITableResult table(float x,float y,bool down,const InputKeyEvent *events,size_t count,
                           int rows,UITableSort *sort_state) {
  UIFrameInput f={.width=640,.height=480,.mouse_x=x,.mouse_y=y,.mouse_down=down,.delta_time=.016f,
                 .events=events,.event_count=count};
  CHECK(ui_begin_frame_input(&f));
  UITableResult r=ui_table("table",font,bounds,columns,3,rows,cell,NULL,&selected,sort_state);
  ui_end_frame(); return r;
}
static UITableResult click_at(float x,float y,int rows) {
  table(x,y,false,NULL,0,rows,&sort); table(x,y,true,NULL,0,rows,&sort);
  return table(x,y,false,NULL,0,rows,&sort);
}
static void reset_columns(void) {
  columns[0]=(UITableColumn){.label="Name",.width=150,.sortable=true};
  columns[1]=(UITableColumn){.label="Kind",.width=100,.min_width=60};
  columns[2]=(UITableColumn){.label="Size",.width=80,.align=UI_TABLE_ALIGN_RIGHT,.sortable=true};
  sort=(UITableSort){.column=-1}; selected=-1;
}
static void rows_and_selection(void) {
  UIContext *c=context(); reset_columns();
  float h=ui_get_theme().row_height;
  /* Only rows on screen are requested, even with many rows. */
  cell_calls=0; max_row_seen=-1; label_count=0;
  UITableResult r=table(-20,-20,false,NULL,0,10000,&sort);
  int visible=(int)ceilf((bounds.h-h)/h)+1;
  CHECK(cell_calls>0&&cell_calls<=visible*3&&max_row_seen<visible);
  CHECK(r.clicked_index==-1&&r.activated_index==-1&&!r.selection_changed);
  bool name=false,kind=false;
  for(int i=0;i<label_count;++i) { name|=!strcmp(label_trace[i],"Name"); kind|=!strcmp(label_trace[i],"Kind"); }
  CHECK(name&&kind);
  /* Click on the third row selects it; a repeat click is still reported. */
  float y3=bounds.y+h+2*h+h*.5f;
  r=click_at(60,y3,10000); CHECK(selected==2&&r.clicked_index==2&&r.selection_changed);
  r=click_at(60,y3,10000); CHECK(selected==2&&r.clicked_index==2&&!r.selection_changed);
  /* Keyboard: one Tab stop, then Down/End/PageUp/Home and Enter. */
  InputKeyEvent e=key(PLATFORM_KEY_TAB,0); table(-20,-20,false,&e,1,10000,&sort); focus("table/view");
  e=key(PLATFORM_KEY_DOWN,0); r=table(-20,-20,false,&e,1,10000,&sort); CHECK(selected==3&&r.selection_changed);
  max_row_seen=-1;
  e=key(PLATFORM_KEY_END,0); table(-20,-20,false,&e,1,10000,&sort); CHECK(selected==9999);
  table(-20,-20,false,NULL,0,10000,&sort); CHECK(max_row_seen==9999); /* revealed */
  e=key(PLATFORM_KEY_PAGE_UP,0); table(-20,-20,false,&e,1,10000,&sort); CHECK(selected<9999&&selected>9980);
  e=key(PLATFORM_KEY_HOME,0); table(-20,-20,false,&e,1,10000,&sort); CHECK(selected==0);
  e=key(PLATFORM_KEY_ENTER,0); r=table(-20,-20,false,&e,1,10000,&sort); CHECK(r.activated_index==0);
  /* Fewer rows than the selection: cleared, not left dangling. */
  r=table(-20,-20,false,NULL,0,0,&sort); CHECK(selected==-1&&r.selection_changed);
  /* No rows: no cell requests and no Tab stop. */
  cell_calls=0; table(-20,-20,false,NULL,0,0,&sort); CHECK(cell_calls==0);
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
}
static void sorting_and_resizing(void) {
  UIContext *c=context(); reset_columns();
  float hy=bounds.y+ui_get_theme().row_height*.5f;
  /* Sortable header: first click ascending, second descending. The table only
   * reports the request; data order is the caller's. */
  UITableResult r=click_at(bounds.x+60,hy,20);
  CHECK(r.sort_changed&&sort.column==0&&!sort.descending);
  r=click_at(bounds.x+60,hy,20); CHECK(r.sort_changed&&sort.column==0&&sort.descending);
  r=click_at(bounds.x+290,hy,20); CHECK(r.sort_changed&&sort.column==2&&!sort.descending);
  /* A header that is not sortable, or no sort state, changes nothing. */
  r=click_at(bounds.x+200,hy,20); CHECK(!r.sort_changed&&sort.column==2);
  table(bounds.x+60,hy,false,NULL,0,20,NULL); table(bounds.x+60,hy,true,NULL,0,20,NULL);
  r=table(bounds.x+60,hy,false,NULL,0,20,NULL); CHECK(!r.sort_changed&&sort.column==2);
  /* Dragging the right edge of Name resizes it and does not sort. */
  float edge=bounds.x+columns[0].width;
  table(edge,hy,false,NULL,0,20,&sort); table(edge,hy,true,NULL,0,20,&sort);
  r=table(edge+40,hy,true,NULL,0,20,&sort); CHECK(r.column_resized&&columns[0].width==190);
  r=table(edge+40,hy,false,NULL,0,20,&sort); CHECK(!r.sort_changed&&sort.column==2&&columns[0].width==190);
  /* Never below min_width: Kind stops at 60, Name at the default 24. */
  edge=bounds.x+columns[0].width+columns[1].width;
  table(edge,hy,false,NULL,0,20,&sort); table(edge,hy,true,NULL,0,20,&sort);
  table(edge-200,hy,true,NULL,0,20,&sort); CHECK(columns[1].width==60); /* even mid-drag */
  table(edge-200,hy,false,NULL,0,20,&sort); CHECK(columns[1].width==60);
  columns[0].width=5; r=table(-20,-20,false,NULL,0,20,&sort); CHECK(r.column_resized&&columns[0].width==24);
  CHECK(ui_context_error(c).code==UI_ERROR_NONE);
  CHECK(ui_context_destroy(c));
}
static void invalid_input(void) {
  UIContext *c=context(); reset_columns();
  #define REJECTED(call) do { begin(NULL,0); UITableResult r=(call); ui_end_frame(); \
    UIErrorInfo e=ui_context_error(c); CHECK(e.code==UI_ERROR_ARGUMENT&&e.operation==UI_OPERATION_TABLE); \
    CHECK(r.clicked_index==-1&&r.activated_index==-1); ui_context_clear_error(c); } while(0)
  REJECTED(ui_table("t",font,bounds,columns,0,5,cell,NULL,&selected,&sort));
  REJECTED(ui_table("t",font,bounds,columns,UI_TABLE_MAX_COLUMNS+1,5,cell,NULL,&selected,&sort));
  REJECTED(ui_table("t",font,bounds,columns,3,5,NULL,NULL,&selected,&sort));
  REJECTED(ui_table("t",font,bounds,columns,3,UI_TABLE_MAX_ROWS+1,cell,NULL,&selected,&sort));
  REJECTED(ui_table("t",font,bounds,columns,3,5,cell,NULL,NULL,&sort));
  REJECTED(ui_table("t",font,(UIRect){0,0,100,10},columns,3,5,cell,NULL,&selected,&sort));
  sort.column=3; REJECTED(ui_table("t",font,bounds,columns,3,5,cell,NULL,&selected,&sort)); sort.column=-1;
  columns[1].width=NAN; REJECTED(ui_table("t",font,bounds,columns,3,5,cell,NULL,&selected,&sort)); columns[1].width=100;
  columns[2].label=NULL; REJECTED(ui_table("t",font,bounds,columns,3,5,cell,NULL,&selected,&sort));
  #undef REJECTED
  CHECK(ui_context_destroy(c));
}
int main(void) {
  rows_and_selection(); sorting_and_resizing(); invalid_input();
  CHECK(clips==0);
  puts("UI table: PASS (visible-only cells, click/keyboard selection, reveal, sort requests, column resize and minimums, invalid input)");
  return 0;
}
