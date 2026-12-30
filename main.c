// SPDX-License-Identifier: GPL-3.0-or-later
#include "wup.h"
#include "clock.h"
#include "ranking.h"
#include <time.h>
#include <stdio.h>
#include <stdint.h>
WUP_APP("Rhythm Pad");
typedef enum { TM_MINUS, TM_PLUS, TS_MINUS, TS_PLUS, T_START, T_RESET,
    M_MINUS, M_PLUS, M_METER, M_TAP, M_START, M_MUTE, S_START, S_RESET, S_TOP } Action;
typedef struct { int x,y,w,h; Action id; } Button;
static const Button buttons[] = {
    {35,186,86,39,TM_MINUS},{132,186,86,39,TM_PLUS},
    {230,186,84,39,TS_MINUS},{325,186,83,39,TS_PLUS},
    {35,232,240,40,T_START},{286,232,122,40,T_RESET},
    {458,268,108,48,M_MINUS},{577,268,108,48,M_PLUS},
    {696,268,122,48,M_METER},{458,334,112,64,M_TAP},
    {581,334,151,64,M_START},{743,334,75,64,M_MUTE},
    {35,359,240,44,S_START},{286,359,122,44,S_RESET},
    {300,294,108,32,S_TOP}
};
static const px_t bg=RGB(9,15,28), panel=RGB(19,29,47), white=RGB(235,243,250),
    dim=RGB(149,169,193), turquoise=RGB(48,221,183), orange=RGB(255,178,75),
    button=RGB(42,56,79), alert=RGB(255,107,117);
static Timer timer = {.preset=300,.remaining=300*SECOND};
static Stopwatch stopwatch;
static Ranking ranking;
static uint32_t stopwatch_id;
static int show_ranking, ranking_error;
static Metro metro = {.bpm=120,.meter=4,.beat=-1};
static int muted, focus=0, sound_ok;
static uint64_t last_tap, tap_sum, light_until, alarm_end, next_alarm;
static int taps;
static int16_t pcm[2*1920];

static void load_ranking(void) {
    ranking_init(&ranking);
    FILE *f=fopen("ranking.dat","rb");
    if(!f)return;
    Ranking saved;
    int ok=fread(&saved,1,sizeof(saved),f)==sizeof(saved)&&ranking_valid(&saved);
    fclose(f);
    if(ok)ranking=saved; else ranking_error=1;
}
static void save_ranking(void) {
    FILE *f=fopen("ranking.tmp","wb");
    if(!f){ranking_error=1;return;}
    int ok=fwrite(&ranking,1,sizeof(ranking),f)==sizeof(ranking);
    if(fclose(f)!=0)ok=0;
    if(ok&&rename("ranking.tmp","ranking.dat")==0)ranking_error=0;
    else ranking_error=1;
}
static void save_stopwatch(uint64_t now) {
    if(!stopwatch_id)return;
    RankEntry e={.id=stopwatch_id,.duration=stopwatch_elapsed(&stopwatch,now)};
    if(wup_time_known()){
        time_t wall=time(NULL);
        struct tm *tm=localtime(&wall);
        if(tm){
            e.date=(uint32_t)(tm->tm_year+1900)*10000u+(uint32_t)(tm->tm_mon+1)*100u+(uint32_t)tm->tm_mday;
            e.clock=(uint32_t)tm->tm_hour*10000u+(uint32_t)tm->tm_min*100u+(uint32_t)tm->tm_sec;
        }
    }
    if(ranking_upsert(&ranking,e))save_ranking();
}
static void format_elapsed(char *out,unsigned n,uint64_t elapsed) {
    unsigned secs=(unsigned)((elapsed/SECOND)%36000000ULL);
    unsigned tenth=(unsigned)((elapsed/100000ULL)%10);
    snprintf(out,n,"%02u:%02u:%02u.%u",secs/3600,(secs/60)%60,secs%60,tenth);
}
static void tone_click(int alarm) {
    if (!sound_ok || (muted && !alarm)) return;
    const int frames=alarm?1920:960, period=alarm?48:32;
    const int volume=alarm?10000:8500;
    // Short, independently generated click. Envelope avoids discontinuities.
    for (int i=0;i<frames;i++) {
        int p=i%period;
        int tri=(p<period/2?p:period-p)*4-period;
        int env=i<48?i*frames/48:frames-i;
        int sample=tri*volume/period*env/frames;
        pcm[2*i]=pcm[2*i+1]=(int16_t)sample;
    }
    if (wup_audio_room()>=frames) wup_audio_queue(pcm,frames);
}
static void tap(uint64_t now) {
    if (taps && now-last_tap>=200000 && now-last_tap<=2000000 && taps<8) {
        tap_sum+=now-last_tap; taps++;
        metro_bpm(&metro,(int)((60*SECOND*(taps-1)+tap_sum/2)/tap_sum),now);
    } else { taps=1; tap_sum=0; }
    last_tap=now;
}
static void apply(Action a,uint64_t now) {
    if (a<=T_RESET) focus=0; else if(a<=M_MUTE) focus=1; else focus=2;
    switch(a) {
        case TM_MINUS: timer_adjust(&timer,-60); break;
        case TM_PLUS: timer_adjust(&timer,60); break;
        case TS_MINUS: timer_adjust(&timer,-15); break;
        case TS_PLUS: timer_adjust(&timer,15); break;
        case T_START: alarm_end=0; timer_toggle(&timer,now); break;
        case T_RESET: alarm_end=0; timer_reset(&timer); break;
        case M_MINUS: metro_bpm(&metro,metro.bpm-1,now); taps=0; break;
        case M_PLUS: metro_bpm(&metro,metro.bpm+1,now); taps=0; break;
        case M_METER: metro.meter=metro.meter==8?1:metro.meter+1; if(metro.playing)metro_start(&metro,now); break;
        case M_TAP: tap(now); break;
        case M_START: metro_toggle(&metro,now); light_until=0; break;
        case M_MUTE: muted=!muted; break;
        case S_START:
            if(!stopwatch_id)stopwatch_id=ranking_begin(&ranking);
            stopwatch_toggle(&stopwatch,now);
            if(!stopwatch.running)save_stopwatch(now);
            break;
        case S_RESET:
            if(stopwatch.running)save_stopwatch(now);
            stopwatch_reset(&stopwatch); stopwatch_id=0; break;
        case S_TOP: show_ranking=1; break;
    }
}
static void text(const font_t *f,int cx,int y,const char *s,px_t c){gfx_text_c(f,cx,y,s,c);}
static void box(int x,int y,int w,int h,int radius,px_t c){gfx_rrect(x,y,w,h,radius,c,256);}
static void draw_button(const Button *b,const char *label,px_t c,px_t ink){
    box(b->x,b->y,b->w,b->h,12,c);
    text(&font_body,b->x+b->w/2,b->y+b->h/2+7,label,ink);
}
static void draw(uint64_t now) {
    char buf[64],meter[16];
    gfx_fill(0,0,GFX_W,GFX_H,bg);
    gfx_text(&font_title,24,44,"RHYTHM PAD",white);
    gfx_text(&font_small,662,40,"Wii U GamePad",dim);
    box(18,65,404,214,18,panel); box(18,287,404,129,18,panel);
    box(440,65,396,351,22,panel);
    if(focus==1)gfx_rrect_outline(440,65,396,351,22,2,orange);
    else if(focus==2)gfx_rrect_outline(18,287,404,129,18,2,turquoise);
    else gfx_rrect_outline(18,65,404,214,18,2,turquoise);
    gfx_text(&font_label,35,96,"TEMPORIZADOR",turquoise);
    gfx_text(&font_label,458,102,"METRONOMO",orange);
    int sec=(int)((timer.remaining+SECOND-1)/SECOND);
    snprintf(buf,sizeof(buf),"%02d:%02d",sec/60,sec%60);
    text(&font_big,220,143,buf,timer.expired?alert:white);
    text(&font_small,220,165,timer.expired?"TIEMPO TERMINADO":timer.running?"EN MARCHA":"LISTO / PAUSA",dim);
    box(35,174,373,7,3,button);
    uint64_t total=(uint64_t)timer.preset*SECOND;
    int fill=total?(int)(timer.remaining*373/total):0;
    if(fill>373)fill=373;
    if(fill>0)box(35,174,fill,7,3,turquoise);
    gfx_text(&font_label,35,313,"CRONOMETRO",turquoise);
    format_elapsed(buf,sizeof(buf),stopwatch_elapsed(&stopwatch,now));
    text(&font_title,220,349,buf,white);
    snprintf(buf,sizeof(buf),"%d BPM",metro.bpm);
    text(&font_big,638,174,buf,white);
    int width=metro.meter*31, start=638-width/2+15;
    for(int i=0;i<metro.meter;i++) {
        int lit=metro.playing && metro.beat==i && now<light_until;
        gfx_circle(start+31*i,208,lit?13:9,lit?orange:button,256);
        if(i==0 && !lit)gfx_circle(start+31*i,208,4,dim,256);
    }
    text(&font_small,638,255,metro.playing?"EN MARCHA":"LISTO / PAUSA",dim);
    snprintf(meter,sizeof(meter),"%d / 4",metro.meter);
    const char *labels[]={"-1 min","+1 min","-15 s","+15 s",timer.running?"PAUSAR":"INICIAR","RESET",
        "- BPM","+ BPM",meter,"TAP",metro.playing?"PARAR":"INICIAR",muted?"MUDO":"SON",stopwatch.running?"PAUSAR":"INICIAR","RESET","TOP 10"};
    for(unsigned i=0;i<sizeof(buttons)/sizeof(buttons[0]);i++){
        px_t col=button,ink=white;
        if(buttons[i].id==T_START||buttons[i].id==S_START){col=turquoise;ink=bg;}
        if(buttons[i].id==M_START){col=orange;ink=bg;}
        if(buttons[i].id==S_TOP){col=RGB(32,78,79);ink=turquoise;}
        if((timer.running && i<4))ink=dim;
        draw_button(&buttons[i],labels[i],col,ink);
    }
    text(&font_small,427,441,focus==1?"<- / -> Seccion  |  Arriba/abajo BPM  |  A Iniciar/parar  |  X Tap  |  Y Silencio":focus==2?"<- / -> Seccion  |  A Iniciar/pausa cronometro  |  X Reset":"<- / -> Seccion  |  Arriba/abajo min  |  A Iniciar/pausa  |  X Reset",dim);
    text(&font_small,427,466,sound_ok?"B Salir  |  Tres herramientas independientes  |  Pulsa izquierda otra vez para cronometro":"B Salir  |  Audio no disponible: indicador visual activo",dim);
    gfx_present_all();
}
static void draw_ranking(void) {
    char value[64],stamp[64],position[8];
    gfx_fill(0,0,GFX_W,GFX_H,bg);
    gfx_text(&font_title,24,44,"TOP 10 CRONOMETRO",white);
    Button back={720,14,114,42,S_TOP};
    draw_button(&back,"VOLVER",button,white);
    gfx_text(&font_small,42,76,"PUESTO",dim);
    gfx_text(&font_small,178,76,"DURACION",dim);
    gfx_text(&font_small,455,76,"FECHA Y HORA",dim);
    for(unsigned i=0;i<RANK_LIMIT;i++){
        int y=84+(int)i*34;
        box(20,y,814,31,9,i==0&&ranking.count?RGB(28,66,63):panel);
        snprintf(position,sizeof(position),"%02u",i+1);
        text(&font_body,75,y+23,position,i==0&&ranking.count?turquoise:dim);
        if(i<ranking.count){
            const RankEntry *e=&ranking.entries[i];
            format_elapsed(value,sizeof(value),e->duration);
            gfx_text(&font_body,178,y+23,value,white);
            if(e->date)snprintf(stamp,sizeof(stamp),"%02lu/%02lu/%04lu  %02lu:%02lu:%02lu",
                (unsigned long)(e->date%100),(unsigned long)((e->date/100)%100),(unsigned long)(e->date/10000),
                (unsigned long)(e->clock/10000),(unsigned long)((e->clock/100)%100),(unsigned long)(e->clock%100));
            else snprintf(stamp,sizeof(stamp),"Fecha/hora no disponible");
            gfx_text(&font_body,455,y+23,stamp,dim);
        } else {
            gfx_text(&font_body,178,y+23,"--:--:--.-",dim);
        }
    }
    text(&font_small,427,447,ranking_error?"No se pudo guardar el ranking. Comprueba el almacenamiento.":"Los tiempos se guardan al pausar o reiniciar. Mayor duracion primero.",ranking_error?alert:dim);
    text(&font_small,427,469,"B Volver  |  El temporizador y metronomo siguen funcionando",dim);
    gfx_present_all();
}
int main(void) {
    wup_screen();
    load_ranking();
    sound_ok=wup_audio_open()==0;
    Clock clock={.previous=wup_us()};
    unsigned prev=wup_buttons();
    int touch_prev=0,tx=0,ty=0;
    uint64_t next_draw=0;
    for(;;) {
        uint64_t now=clock_update(&clock,wup_us());
        unsigned held=wup_buttons(), press=held & ~prev;
        prev=held;
        int dirty=0;
        if(press & WUP_B){
            if(show_ranking){show_ranking=0;dirty=1;}
            else {if(stopwatch.running)save_stopwatch(now);break;}
        } else if(!show_ranking){
        if(press & WUP_LEFT){focus=focus==0?2:0;dirty=1;}
        if(press & WUP_RIGHT){focus=1;dirty=1;}
        if(press & WUP_A){apply(focus==1?M_START:focus==2?S_START:T_START,now);dirty=1;}
        if(press & WUP_X){apply(focus==1?M_TAP:focus==2?S_RESET:T_RESET,now);dirty=1;}
        if(press & WUP_Y){apply(focus==1?M_MUTE:focus==2?S_RESET:T_RESET,now);dirty=1;}
        if(focus!=2){
            if(press & WUP_UP){apply(focus==1?M_PLUS:TM_PLUS,now);dirty=1;}
            if(press & WUP_DOWN){apply(focus==1?M_MINUS:TM_MINUS,now);dirty=1;}
            if(press & WUP_L){apply(focus==1?M_MINUS:TS_MINUS,now);dirty=1;}
            if(press & WUP_R){apply(focus==1?M_PLUS:TS_PLUS,now);dirty=1;}
        }
        }
        int touching=wup_touch(&tx,&ty);
        if(touching&&!touch_prev) {
            if(show_ranking){
                if(tx>=720&&tx<834&&ty>=14&&ty<56){show_ranking=0;dirty=1;}
            } else for(unsigned i=0;i<sizeof(buttons)/sizeof(buttons[0]);i++){
                const Button *b=&buttons[i];
                if(tx>=b->x && tx<b->x+b->w && ty>=b->y && ty<b->y+b->h){
                    apply(b->id,now);dirty=1;break;
                }
            }
        }
        touch_prev=touching;
        if(timer_tick(&timer,now)){alarm_end=now+3*SECOND; next_alarm=now; dirty=1;}
        int beat=metro_tick(&metro,now);
        int alarm=alarm_end && now<alarm_end && now>=next_alarm;
        if(alarm){tone_click(1);next_alarm=now+300000;}
        if(beat>=0){light_until=now+100000; if(!alarm)tone_click(0); dirty=1;}
        if(alarm_end && now>=alarm_end)alarm_end=0;
        if(dirty||now>=next_draw){if(show_ranking)draw_ranking();else draw(now);next_draw=now+100000;}
        wup_sleep(4);
    }
    if(sound_ok)wup_audio_close();
    return 0;
}
