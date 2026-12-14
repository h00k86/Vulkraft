#include "ui_reference_scene.h"
#include "ui/file_picker.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Table demo data: a static asset list, displayed through asset_order. */
static const struct { const char *name,*kind; int kib; } assets[12]={
  {"albero.glb","Modello",2310},{"cielo.ktx2","Texture",8192},{"erba.png","Texture",512},
  {"faro.glb","Modello",1408},{"luce.json","Preset",3},{"muro.png","Texture",1024},
  {"nave.glb","Modello",5120},{"nebbia.json","Preset",2},{"pietra.png","Texture",768},
  {"ponte.glb","Modello",3072},{"roccia.ktx2","Texture",4096},{"sole.json","Preset",1}};
static const char *asset_cell(void *user,int row,int column,char *scratch,size_t size) {
  const UIReferenceScene *s=user; int a=s->asset_order[row];
  if(column==0) return assets[a].name;
  if(column==1) return assets[a].kind;
  snprintf(scratch,size,"%d KiB",assets[a].kib); return scratch;
}
static int asset_sort_column,asset_sort_sign;
static int asset_compare(const void *left,const void *right) {
  int a=*(const int *)left,b=*(const int *)right,order;
  if(asset_sort_column==2) order=(assets[a].kib>assets[b].kib)-(assets[a].kib<assets[b].kib);
  else order=strcmp(asset_sort_column?assets[a].kind:assets[a].name,asset_sort_column?assets[b].kind:assets[b].name);
  return order?order*asset_sort_sign:a-b; /* stable on ties */
}
/* The caller sorts and keeps the same asset selected after reordering. */
static void asset_sort(UIReferenceScene *s) {
  int chosen=s->asset_selection>=0?s->asset_order[s->asset_selection]:-1;
  asset_sort_column=s->asset_sort.column; asset_sort_sign=s->asset_sort.descending?-1:1;
  qsort(s->asset_order,12,sizeof(int),asset_compare);
  s->asset_selection=-1;
  for(int i=0;i<12;++i) if(s->asset_order[i]==chosen) s->asset_selection=i;
}
size_t ui_reference_navigation_events(int frame,InputKeyEvent *event) {
  static const int keys[]={0,PLATFORM_KEY_TAB,0,PLATFORM_KEY_TAB,PLATFORM_KEY_SPACE,
    PLATFORM_KEY_TAB,PLATFORM_KEY_RIGHT,PLATFORM_KEY_TAB,PLATFORM_KEY_TAB,
    PLATFORM_KEY_ENTER,PLATFORM_KEY_DOWN,PLATFORM_KEY_ENTER,PLATFORM_KEY_TAB,
    PLATFORM_KEY_SPACE,PLATFORM_KEY_TAB,PLATFORM_KEY_ENTER,PLATFORM_KEY_TAB,
    PLATFORM_KEY_ENTER,PLATFORM_KEY_TAB,PLATFORM_KEY_ENTER,PLATFORM_KEY_TAB,
    PLATFORM_KEY_TAB,PLATFORM_KEY_TAB,PLATFORM_KEY_ENTER,
    PLATFORM_KEY_TAB,PLATFORM_KEY_TAB,PLATFORM_KEY_ENTER,PLATFORM_KEY_ESCAPE,
    PLATFORM_KEY_TAB,PLATFORM_KEY_TAB};
  if(frame==2) { *event=(InputKeyEvent){.kind=INPUT_CHARACTER,.codepoint='x'}; return 1; }
  if(frame<=0 || frame>=(int)(sizeof(keys)/sizeof(keys[0]))) return 0;
  *event=(InputKeyEvent){.kind=INPUT_KEY,.key=keys[frame],.action=PLATFORM_PRESS,
                       .mods=(frame==21||frame==22||frame==28||frame==29)?PLATFORM_MOD_SHIFT:0};
  return 1;
}
bool ui_reference_navigation_result(const UIReferenceScene *s) {
  return !strcmp(s->text,"x") && !s->checked && fabsf(s->value-.51f)<.0001f &&
         s->choice==1 && s->light && s->clicks==2 && !s->dialog && !ui_file_picker_is_open("reference/picker") &&
         !strcmp(ui_keyboard_focus_id(),"reference/count");
}
void ui_reference_init(UIReferenceScene *s) {
  *s=(UIReferenceScene){.value=.5f,.checked=true,.exposure=1};
  s->split_ratio=.5f; s->accent=ui_theme_dark().accent;
  s->list_selection=s->tree_selection=-1;
  s->asset_columns[0]=(UITableColumn){.label="Nome",.width=220,.min_width=80,.sortable=true};
  s->asset_columns[1]=(UITableColumn){.label="Tipo",.width=140,.sortable=true};
  s->asset_columns[2]=(UITableColumn){.label="Dimensione",.width=120,.align=UI_TABLE_ALIGN_RIGHT,.sortable=true};
  s->asset_sort=(UITableSort){.column=0}; s->asset_selection=-1;
  for(int i=0;i<12;++i) s->asset_order[i]=i;
  snprintf(s->source,sizeof(s->source),"// Sorgente UTF-8: città è prova\nvoid main() {\n\t// Modifica questo testo\n}\n");
  s->rgba=(UIColorRGBA){.2f,.4f,.8f,.65f};
  s->nodes[0]=(UITreeNode){"scene","Scena",0,true,false};
  s->nodes[1]=(UITreeNode){"objects","Oggetti",1,true,false};
  s->nodes[2]=(UITreeNode){"box","Box",2,false,false};
  s->nodes[3]=(UITreeNode){"light","Luce",2,false,false};
  s->nodes[4]=(UITreeNode){"bones","Ossa",1,false,false};
  snprintf(s->text,sizeof(s->text),"Caffè € — testo UTF-8");
}
static void reference_accent(UIReferenceScene *s) {
  UITheme theme=ui_get_theme();
  theme.accent=s->accent;
  theme.selected=(UIColor){theme.panel.r*.75f+s->accent.r*.25f,
    theme.panel.g*.75f+s->accent.g*.25f,theme.panel.b*.75f+s->accent.b*.25f};
  ui_set_theme(theme);
}
void ui_reference_draw(UIReferenceScene *s,Font *font,float width,float height,const char *root) {
  if(width<120||height<120) return;
  UIPanel panel=ui_panel_begin("reference","UI Framework — riferimento",font,
                               (UIRect){20,20,width-40,height-40},1);
  if(panel.clip_pushed) {
    UIScrollScope scroll=ui_scroll_begin("reference/scroll",panel.content,1);
    if(scroll.clip_pushed) {
      UIPropertyLayout p=ui_property_layout_begin(scroll.layout.bounds.x,
        scroll.layout.cursor_y,scroll.layout.bounds.w,1);
      if(!s->layout_demo) {
      ui_property_note(&p,font,"Stessa scena, backend indipendenti. Scorri per vedere tutti i controlli.");
      ui_property_text(&p,"reference/text",font,"Testo UTF-8",s->text,sizeof(s->text));
      ui_property_checkbox(&p,"reference/check",font,"Abilitato",&s->checked);
      ui_property_slider(&p,"reference/slider",font,"Valore",&s->value,0,1,NULL);
      const char *options[]={"Prima scelta","Seconda scelta","Terza scelta"};
      ui_property_dropdown(&p,"reference/select",font,"Selezione",options,3,&s->choice);
      if(ui_property_toggle(&p,"reference/theme",font,"Tema chiaro",&s->light)) {
        ui_set_theme(s->light?ui_theme_light():ui_theme_dark());
        if(s->custom_accent) reference_accent(s);
        else s->accent=ui_get_theme().accent;
      }
      if(ui_property_action(&p,"reference/count",font,"Incrementa",false)) ++s->clicks;
      char count[64]; snprintf(count,sizeof(count),"%d",s->clicks);
      ui_property_value(&p,font,"Click",count);
      if(ui_property_action(&p,"reference/dialog",font,"Apri dialogo",false)) s->dialog=true;
      if(ui_property_action(&p,"reference/file",font,"Scegli file",false)) {
        UIFilePickerRequest request={.mode=UI_FILE_PICKER_OPEN,.root_directory=root,.image_preview=true};
        ui_file_picker_open("reference/picker","Scegli un file",&request);
      }
      ui_property_value(&p,font,"Percorso",s->path[0]?s->path:"Nessun file selezionato");
      for(int i=0;i<12;++i) {
        char row[96]; snprintf(row,sizeof(row),"Riga %02d — contenuto per verificare scroll e clipping",i+1);
        ui_property_note(&p,font,row);
      }
      }
      const UITab tabs[]={{"Colonne",false},{"Righe",false},{"Non disponibile",true}};
      ui_tabs("reference/layout-tabs",font,(UIRect){p.x,p.cursor_y,p.width,32},tabs,3,&s->layout_tab);
      p.cursor_y+=40;
      UIRect first,second;
      ui_splitter("reference/layout-split",(UIRect){p.x,p.cursor_y,p.width,180},
        s->layout_tab==0?UI_SPLIT_COLUMNS:UI_SPLIT_ROWS,8,48,48,&s->split_ratio,&first,&second);
      UIPanel left=ui_panel_begin("reference/first","Primo pannello",font,first,1);
      if(left.clip_pushed) {
        UIPropertyLayout content=ui_property_layout_begin(left.content.x,left.content.y,left.content.w,1);
        ui_property_note(&content,font,"Trascina il separatore");
      }
      ui_panel_end(&left);
      UIPanel right=ui_panel_begin("reference/second","Secondo pannello",font,second,1);
      if(right.clip_pushed) {
        UIPropertyLayout content=ui_property_layout_begin(right.content.x,right.content.y,right.content.w,1);
        ui_property_note(&content,font,"Oppure Tab e frecce");
      }
      ui_panel_end(&right);
      p.cursor_y+=188;
      if(ui_property_action(&p,"reference/basic",font,"Widget basilari",false)) s->basic_dialog=true;
      if(ui_property_action(&p,"reference/options",font,"Opzioni aspetto",false)) s->options=true;
      if(ui_property_action(&p,"reference/components",font,"Componenti e colore RGBA/HSV",false)) s->components=true;
      ui_property_layout_commit(&scroll.layout,&p);
    }
    ui_scroll_end(&scroll);
  }
  ui_panel_end(&panel);
  if(s->dialog) {
    float x,y,w,h;
    if(ui_modal_begin("reference/modal","Dialogo",font,440,220,&s->dialog,&x,&y,&w,&h)) {
      UIPropertyLayout p=ui_property_layout_begin(x+12,y+12,w-24,1);
      ui_property_note(&p,font,"Dialogo modale: il contenuto sottostante non riceve input.");
      if(ui_property_action(&p,"reference/close",font,"Chiudi",false)) s->dialog=false;
    }
    ui_modal_end("reference/modal",s->dialog);
  }
  if(s->basic_dialog) {
    float x,y,w,h;
    if(ui_modal_begin("reference/basic-modal","Widget basilari",font,600,420,&s->basic_dialog,&x,&y,&w,&h)) {
      UIPropertyLayout p=ui_property_layout_begin(x+12,y+12,w-24,1);
      ui_property_note(&p,font,"Scegli una modalita'; soffermati sulle opzioni per l'aiuto.");
      const char *labels[]={"Locale","Remoto","Non disponibile"};
      for(int i=0;i<3;++i) {
        char id[64]; snprintf(id,sizeof(id),"reference/radio/%d",i);
        UIRect row={p.x,ui_property_layout_next_row(&p),p.width,p.row_height};
        ui_radio_button(id,font,row,labels[i],i,&s->radio_choice,i==2);
        ui_tooltip(id,font,row,i==0?"Elaborazione su questo computer.":"Elaborazione su un server remoto.",.5f);
      }
      ui_progress_bar(font,(UIRect){p.x,ui_property_layout_next_row(&p),p.width,p.row_height},s->value,false,0,NULL);
      ui_progress_bar(font,(UIRect){p.x,ui_property_layout_next_row(&p),p.width,p.row_height},0,true,
        (float)(ui_frame_serial_hint()%3600)/60,"Operazione in corso");
      ui_property_password(&p,"reference/password",font,"Password",s->password,sizeof(s->password),&s->password_revealed);
      if(ui_property_action(&p,"reference/basic-close",font,"Chiudi",false)) s->basic_dialog=false;
    }
    ui_modal_end("reference/basic-modal",s->basic_dialog);
  }
  if(s->options) {
    float x,y,w,h;
    if(ui_modal_begin("reference/options-modal","Opzioni aspetto",font,560,400,&s->options,&x,&y,&w,&h)) {
      UIPropertyLayout p=ui_property_layout_begin(x+12,y+12,w-24,1);
      const UIColorPickerOptions color_options={.integer_channels=true};
      if(ui_property_color_ex(&p,"reference/accent",font,"Colore di accento",&s->accent,
                              &color_options,NULL)) {
        s->custom_accent=true; reference_accent(s);
      }
      if(ui_property_action(&p,"reference/reset-accent",font,"Ripristina colore predefinito",false)) {
        UITheme defaults=s->light?ui_theme_light():ui_theme_dark(),theme=ui_get_theme();
        theme.accent=defaults.accent; theme.selected=defaults.selected; ui_set_theme(theme);
        s->accent=defaults.accent; s->custom_accent=false;
      }
      if(ui_property_action(&p,"reference/options-close",font,"Chiudi",false)) s->options=false;
    }
    ui_modal_end("reference/options-modal",s->options);
  }
  if(s->components) {
    float x,y,w,h;
    if(ui_modal_begin("reference/components-modal","Componenti",font,660,620,&s->components,&x,&y,&w,&h)) {
      UIScrollScope content=ui_scroll_begin("reference/components-scroll",(UIRect){x+12,y+12,w-24,h-24},1);
      if(content.clip_pushed) {
        UIPropertyLayout p=ui_property_layout_begin(content.layout.bounds.x,content.layout.cursor_y,content.layout.bounds.w,1);
        const UITab tabs[]={{"Campi, icone, lista e albero",false},{"RGBA e HSV",false},{"Editor testo",false},{"Tabella",false}};
        ui_tabs("reference/component-tabs",font,(UIRect){p.x,p.cursor_y,p.width,32},tabs,4,&s->component_tab);
        p.cursor_y+=40;
        if(s->component_tab==0) {
          UITextInputOptions options={.placeholder="Cerca nella scena..."};
          ui_text_input_ex("reference/search",font,ANCHOR_TOP_LEFT,0,14,p.x,ui_property_layout_next_row(&p),
                            p.width,s->search,sizeof(s->search),&options);
          UIDragFloatOptions exposure={.speed=.01f,.decimals=2};
          ui_property_drag_float(&p,"reference/exposure",font,"Esposizione (trascina)",&s->exposure,-4,4,&exposure);
          UIIconKind kinds[]={UI_ICON_CAMERA,UI_ICON_EYE,UI_ICON_LOCK,UI_ICON_UNLOCK,UI_ICON_FOLDER,UI_ICON_MOVE,UI_ICON_ROTATE,UI_ICON_SCALE};
          const char *names[]={"Camera","Visibile","Blocca","Sblocca","Cartella","Sposta","Ruota","Scala"};
          float row=ui_property_layout_next_row(&p);
          for(int i=0;i<8;++i) {
            UIIcon icon={.kind=kinds[i]}; char id[64]; snprintf(id,sizeof(id),"reference/icon/%d",i);
            UIRect r={p.x+i*40,row,32,28};
            ui_icon_button(id,font,r,&icon,NULL,NULL); ui_tooltip(id,font,r,names[i],.4f);
          }
          p.cursor_y+=8;
          const UIListItem items[]={{"box","Box",false},{"light","Luce",false},{"disabled","Non disponibile",true}};
          ui_list("reference/list",font,(UIRect){p.x,p.cursor_y,p.width,100},items,3,&s->list_selection);
          p.cursor_y+=108;
          UITreeAccessory actions[10];
          for(int i=0;i<5;++i) {
            actions[2*i]=(UITreeAccessory){.node_index=i,.id="visible",.icon={.kind=UI_ICON_EYE},
              .tooltip="Visibile",.selected=!s->node_hidden[i]};
            actions[2*i+1]=(UITreeAccessory){.node_index=i,.id="lock",.icon={.kind=s->node_locked[i]?UI_ICON_LOCK:UI_ICON_UNLOCK},
              .tooltip="Bloccato",.selected=s->node_locked[i]};
          }
          UITreeOptions tree_options={.accessories=actions,.accessory_count=10};
          UICollectionResult event=ui_tree_ex("reference/tree",font,(UIRect){p.x,p.cursor_y,p.width,150},s->nodes,5,&s->tree_selection,&tree_options);
          if(event.accessory_index>=0) {
            int node=actions[event.accessory_index].node_index;
            if(event.accessory_index%2) s->node_locked[node]=!s->node_locked[node];
            else s->node_hidden[node]=!s->node_hidden[node];
          }
          p.cursor_y+=158;
        } else if(s->component_tab==1) {
          const char *modes[]={"RGB","HSV"};
          ui_property_dropdown(&p,"reference/color-mode",font,"Spazio",modes,2,&s->color_mode);
          UIColorPickerOptions options={.integer_channels=true,.mode=s->color_mode?UI_COLOR_HSV:UI_COLOR_RGB};
          ui_property_color_rgba(&p,"reference/rgba",font,"Colore RGBA",&s->rgba,&options,NULL);
        } else if(s->component_tab==3) {
          ui_property_note(&p,font,"Clic sull'intestazione: ordina. Bordo: ridimensiona.");
          UITableResult event=ui_table("reference/assets",font,(UIRect){p.x,p.cursor_y,p.width,280},
            s->asset_columns,3,12,asset_cell,s,&s->asset_selection,&s->asset_sort);
          if(event.sort_changed) asset_sort(s);
          p.cursor_y+=288;
          char status[128];
          if(s->asset_selection>=0) {
            int a=s->asset_order[s->asset_selection];
            snprintf(status,sizeof(status),"%s: %s, %d KiB%s",assets[a].name,assets[a].kind,assets[a].kib,
                     event.activated_index>=0?" (aperto)":"");
          } else snprintf(status,sizeof(status),"Nessun asset selezionato");
          ui_property_note(&p,font,status);
        } else {
          ui_property_note(&p,font,"Invio: nuova riga. Tab: indentazione. Shift+Tab: esci.");
          UITextEditorOptions options={.scale=14,.line_numbers=true};
          UITextEditorResult edit=ui_text_editor("reference/source",font,
            (UIRect){p.x,p.cursor_y,p.width,280},s->source,sizeof(s->source),&options);
          p.cursor_y+=288;
          if(edit.save_requested) s->source_save_requested=true;
          char status[128]; snprintf(status,sizeof(status),"Riga %d, colonna %d%s",edit.line,edit.column,
            s->source_save_requested?" - Ctrl+S ricevuto (demo senza file)":"");
          ui_property_note(&p,font,status);
        }
        ui_property_layout_commit(&content.layout,&p);
      }
      ui_scroll_end(&content);
    }
    ui_modal_end("reference/components-modal",s->components);
  }
  ui_file_picker_draw(font,s->path,sizeof(s->path));
}

/* Selection/undo visual smoke: deliberately does not access the desktop clipboard. */
size_t ui_reference_editing_events(int frame,InputKeyEvent *event) {
  static const int keys[]={0,PLATFORM_KEY_TAB,0,0,0,PLATFORM_KEY_LEFT,0,
    PLATFORM_KEY_Z,PLATFORM_KEY_Z,PLATFORM_KEY_A,0,PLATFORM_KEY_Z,
    PLATFORM_KEY_RIGHT,PLATFORM_KEY_LEFT,PLATFORM_KEY_LEFT};
  if(frame<=0 || frame>=15) return 0;
  unsigned cp=frame==2?0xe8:frame==3?0x20ac:frame==4?0x1f642:frame==6?'x':frame==10?0x4e2d:0;
  *event=(InputKeyEvent){.kind=cp?INPUT_CHARACTER:INPUT_KEY,.codepoint=cp,
      .key=keys[frame],.action=PLATFORM_PRESS,
      .mods=(frame==5||frame==13||frame==14?PLATFORM_MOD_SHIFT:0)|
            (frame==7||frame==8||frame==9||frame==11?PLATFORM_MOD_CONTROL:0)|
            (frame==8?PLATFORM_MOD_SHIFT:0)};
  return 1;
}
bool ui_reference_editing_result(const UIReferenceScene *s) {
  return !strcmp(s->text,"è€x")&&!strcmp(ui_keyboard_focus_id(),"reference/text");
}

size_t ui_reference_layout_events(int frame,InputKeyEvent *event) {
  const int keys[]={0,PLATFORM_KEY_TAB,PLATFORM_KEY_RIGHT,PLATFORM_KEY_TAB,
                   PLATFORM_KEY_DOWN,PLATFORM_KEY_END,PLATFORM_KEY_HOME};
  if(frame<=0||frame>=7) return 0;
  *event=(InputKeyEvent){.kind=INPUT_KEY,.key=keys[frame],.action=PLATFORM_PRESS}; return 1;
}
bool ui_reference_layout_result(const UIReferenceScene *s) {
  return s->layout_tab==1 && fabsf(s->split_ratio-48.0f/172)<.0001f &&
         !strcmp(ui_keyboard_focus_id(),"reference/layout-split");
}

size_t ui_reference_color_events(int frame,InputKeyEvent *event) {
  if(frame<=0||frame>5) return 0;
  *event=(InputKeyEvent){.kind=INPUT_KEY,.key=frame==5?PLATFORM_KEY_ENTER:PLATFORM_KEY_TAB,.action=PLATFORM_PRESS}; return 1;
}
bool ui_reference_color_result(const UIReferenceScene *s) {
  UIColor expected=ui_color_srgb(0x48bd78),actual=ui_get_theme().accent;
  return s->custom_accent && fabsf(actual.r-expected.r)<.0001f &&
    fabsf(actual.g-expected.g)<.0001f && fabsf(actual.b-expected.b)<.0001f;
}

size_t ui_reference_basic_events(int frame,InputKeyEvent *event) {
  const int keys[]={0,PLATFORM_KEY_TAB,PLATFORM_KEY_TAB,PLATFORM_KEY_SPACE,
    PLATFORM_KEY_TAB,0,0,PLATFORM_KEY_TAB,PLATFORM_KEY_SPACE,PLATFORM_KEY_SPACE};
  if(frame<=0||frame>=10) return 0;
  unsigned cp=frame==5?0xe8:frame==6?0x20ac:0;
  *event=(InputKeyEvent){.kind=cp?INPUT_CHARACTER:INPUT_KEY,.codepoint=cp,.key=keys[frame],.action=PLATFORM_PRESS}; return 1;
}
bool ui_reference_basic_result(const UIReferenceScene *s) {
  return s->radio_choice==1 && !s->password_revealed && !strcmp(s->password,"è€");
}
