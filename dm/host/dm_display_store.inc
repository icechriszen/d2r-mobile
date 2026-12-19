// Included by dm_custom.c. Only the game thread writes preferences.
// The platform thread publishes attachment changes separately.
#include "dm_display.h"
#include <pthread.h>
static pthread_mutex_t display_lock=PTHREAD_MUTEX_INITIALIZER;
static dm_display_settings display_value={DM_DISPLAY_AUTO,100,80};
static unsigned display_connection;
static char display_file[1152];

static void display_init(const char *directory) {
    if (!directory || !*directory) return;
    pthread_mutex_lock(&display_lock);
    int n=snprintf(display_file,sizeof display_file,"%s/sw_display.txt",directory);
    if (n<0 || n>=(int)sizeof display_file) display_file[0]=0;
    FILE *f=fopen(display_file,"r");
    dm_display_settings p=dm_display_defaults();
    if (f) {
        unsigned mode,speed,light; char extra;
        if (fscanf(f,"v1 %1u %3u %3u %c",&mode,&speed,&light,&extra)==3 &&
            mode<=DM_DISPLAY_LOCAL && dm_display_valid((dm_display_settings){mode,speed,light}))
            p=(dm_display_settings){mode,speed,light};
        fclose(f);
    }
    display_value=p;
    pthread_mutex_unlock(&display_lock);
}
dm_display_settings dm_display_read(void) {
    pthread_mutex_lock(&display_lock);
    dm_display_settings p=display_value;
    pthread_mutex_unlock(&display_lock);
    return p;
}
unsigned dm_display_connection(void) {
    pthread_mutex_lock(&display_lock);
    unsigned c=display_connection;
    pthread_mutex_unlock(&display_lock);
    return c;
}
void dm_display_update(int attached,int presented) {
    pthread_mutex_lock(&display_lock);
    if (!!attached!=(int)(display_connection&1)) {
        display_connection=(display_connection&~3u)+4u;
        if (display_value.mode==DM_DISPLAY_ONCE) display_value.mode=DM_DISPLAY_LOCAL;
    }
    display_connection=(display_connection&~3u)|(attached?(presented?3u:1u):0u);
    pthread_mutex_unlock(&display_lock);
}
int dm_display_apply(dm_display_settings p,unsigned connection) {
    if (!dm_display_valid(p)) return 0;
    pthread_mutex_lock(&display_lock);
    int ok=0;
    if (display_file[0] && (p.mode!=DM_DISPLAY_ONCE ||
        ((connection&1) && !((connection^display_connection)&~2u)))) {
        char tmp[1180];
        snprintf(tmp,sizeof tmp,"%s.tmp",display_file);
        FILE *f=fopen(tmp,"w");
        if (f) {
            int wrote=fprintf(f,"v1 %d %d %d\n",p.mode!=DM_DISPLAY_AUTO,p.speed,p.light)>0;
            ok=fclose(f)==0 && wrote && rename(tmp,display_file)==0;
            if (ok) display_value=p;
            else remove(tmp);
        }
    }
    pthread_mutex_unlock(&display_lock);
    return ok;
}
