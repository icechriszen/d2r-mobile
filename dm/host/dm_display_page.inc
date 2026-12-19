// Reuse only the native options modal, input filter and dismissal behavior.
// No network operations, cloud state or cloud credentials are used by this page.
#include "dm_display.h"
static dm_display_settings draft;
static unsigned draft_connection;
static int focus_index, display_error, dragging_row=-1;
static const char *display_status(void) {
    unsigned state=dm_display_connection();
    return dm_ui(state&2 ? "dmDisplayActive" : state&1 ? "dmDisplayAttached" : "dmDisplayAbsent");
}
void dm_display_page_open(void) {
    if (!dm_sync_ui_display_open()) return;
    draft_connection=dm_display_connection();
    draft=dm_display_read();
    focus_index=draft.mode;
    display_error=0;
    dragging_row=-1;
    atomic_store(&pad_events,0);
    atomic_store(&scroll_events,0);
    pthread_mutex_lock(&key_mu);
    key_read=key_write;
    pthread_mutex_unlock(&key_mu);
}
static void display_button(int index) {
    if (!dm_sync_ui_display_active()) return;
    display_error=0;
    if (index<3) {
        unsigned token=dm_display_connection();
        if (index==DM_DISPLAY_ONCE && !(token&1)) return;
        draft.mode=index;
        draft_connection=token;
        focus_index=index;
    } else if (index==3) {
        if (dm_display_apply(draft,draft_connection)) dm_sync_ui_close();
        else display_error=1;
    } else if (index==4) {
        draft=dm_display_defaults();
        focus_index=6;
    } else if (index==5) dm_sync_ui_close();
}
static void display_keys(uint64_t ev,int k) {
    if ((ev&DM_BTN_B)||k==1) { dm_sync_ui_close(); return; }
    if ((ev&DM_BTN_A)||k==2) {
        if (focus_index<3 || focus_index>=5)
            display_button(focus_index<3?focus_index:focus_index-2);
        return;
    }
    int max_mode=dm_display_connection()&1 ? 2 : 1;
    int d=(ev&DM_BTN_LEFT)||k==5 ? -1 : (ev&DM_BTN_RIGHT)||k==6 ? 1 : 0;
    if (k==7) {
        focus_index=(focus_index+1)%8;
        if (focus_index==2 && max_mode<2) focus_index=3;
    } else if ((ev&DM_BTN_UP)||k==3) {
        if (focus_index>=5) focus_index=4;
        else if (focus_index==4) focus_index=3;
        else if (focus_index==3) focus_index=draft.mode<=max_mode ? draft.mode : 1;
    } else if ((ev&DM_BTN_DOWN)||k==4) {
        if (focus_index<3) focus_index=3;
        else if (focus_index<5) focus_index++;
    } else if (d) {
        if (focus_index==3 || focus_index==4) {
            dm_display_settings next=draft;
            if (focus_index==3) next.speed+=d*10; else next.light+=d*5;
            if (dm_display_valid(next)) { draft=next; display_error=0; }
        } else {
            int target=focus_index+d;
            if ((target>=0 && target<=max_mode) || (target>=5 && target<8)) focus_index=target;
        }
    }
}
// Resolve the native rectangles again on each event. The renderer owns
// these widgets and may replace the entire tree on a mode change.
int dm_display_slider(uint64_t root,int x,int y,int phase) {
    if (!dm_sync_ui_display_active()) return 0;
    if (phase==1) dragging_row=-1;
    if (phase>=2 && dragging_row<0) return 0;
    uint64_t panel=find(dm_sync_ui_modal(root),"TouchCS_XR",0);
    int row=-1,step=0;
    if (panel && *(uint8_t*)(panel+0x50)) {
        uint64_t list=*(uint64_t*)(panel+0x58),n=*(uint64_t*)(panel+0x60);
        for (int i=0;list && n<128 && i<n;i++) {
            uint64_t w=*(uint64_t*)(list+i*8);
            const char *name=w ? *(const char **)(w+8) : NULL;
            if (!name || strncmp(name,"TouchCS_XRStep",14)) continue;
            uint64_t hit=*(uint64_t*)(*(uint64_t*)w+0x48);
            if (((int(*)(uint64_t,uint64_t))hit)(w,(uint32_t)x|((uint64_t)(uint32_t)y<<32))&1) {
                row=name[14]-'0'; step=atoi(name+16); break;
            }
        }
    }
    if (!phase) return row>=0;
    if (phase==1) dragging_row=row;
    if (dragging_row<0) return 0;
    if (row==dragging_row) {
        focus_index=3+row;
        if (row==0) draft.speed=50+step*10; else draft.light=30+step*5;
        display_error=0;
    }
    if (phase==2) dragging_row=-1;
    return 1;
}
static void display_render(uint64_t w,uint64_t body,uint64_t ev,int k) {
    atomic_store(&scroll_events,0);
    unsigned token=dm_display_connection();
    if (draft.mode==DM_DISPLAY_ONCE && ((token^draft_connection)&~2u)) {
        draft.mode=DM_DISPLAY_LOCAL;
        display_error=1;
    }
    if (focus_index==2 && !(token&1)) focus_index=1;
    display_keys(ev,k);
    if (!dm_sync_ui_display_active()) { ui_show_ours(w,0); return; }
    rect(w,-50,-270,1850,1460);
    rect(body,76,292,1700,1010);
    text(find(w,"TouchCS_Title",0),dm_ui("dmDisplayTitle"));
    text(find(w,"TouchCS_Status",0),display_error ? dm_ui("dmDisplayFailed") : display_status());
    text(find(body,"TouchCS_XRTip",0),dm_ui(draft.mode==0 ? "dmDisplayAutoHint" :
         draft.mode==1 ? "dmDisplayLocalHint" : "dmDisplayOnceHint"));
    uint64_t once=find(body,"TouchCS_XRButton2",0);
    // Both visibility bits must stay set. As on the Rift panel, use
    // the native disabled frame, and reject activation in display_button.
    if (once && dm_widget_is(base(),once,DM_VT_BUTTON)) {
        static const int32_t enabled[4]={0,1,3,2},disabled[4]={2,2,2,2};
        const int32_t *frames=(token&1) ? enabled : disabled;
        if (memcmp((void*)(once+0x6e8),frames,sizeof enabled)) {
            memcpy((void*)(once+0x6e8),frames,sizeof enabled);
            *(int32_t*)(once+0x610)=frames[0];
        }
    }
    rect(find(body,"TouchCS_XRChoice",0),30+550*draft.mode,160,498,7);
    char value[20];
    snprintf(value,sizeof value,"%d%%",draft.speed);
    text(find(body,"TouchCS_XRValue0",0),value);
    snprintf(value,sizeof value,"%d%%",draft.light);
    text(find(body,"TouchCS_XRValue1",0),value);
    rect(find(body,"TouchCS_XRThumb0",0),720+688*(draft.speed-50)/150,351,32,78);
    rect(find(body,"TouchCS_XRThumb1",0),720+688*(draft.light-30)/70,531,32,78);
    uint64_t focus=find(body,"TouchCS_XRFocus",0);
    if (focus_index==3 || focus_index==4)
        rect(focus,16,318+(focus_index-3)*180,1650,144);
    else rect(focus,20+550*(focus_index<3 ? focus_index : focus_index-5),focus_index<3?20:848,518,144);
}
