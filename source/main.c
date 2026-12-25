#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "font.h"

#define SCREEN_W 1280
#define SCREEN_H 720

typedef enum { UI_WARNING = 0, UI_MAIN, UI_RUN } UiScreen;
typedef enum {
    MODE_COLOR_NOISE = 0,
    MODE_FULL_SCREEN,
    MODE_CUSTOM_AREA
} RunMode;

// Паттерны для FULL SCREEN и CUSTOM AREA
typedef enum {
    PAT_RAINBOW = 0,
    PAT_RGB_FIX,
    PAT_STRIPES_H,
    PAT_STRIPES_V,
    PAT_SMALL_NOISE
} Pattern;

static u32 rng_state = 0x12345678;
static u32 rng_next(void){ u32 x=rng_state; x^=x<<13; x^=x>>17; x^=x<<5; rng_state=x; return x; }

static void draw_rect(u32 *fb,int x0,int y0,int w,int h,u32 c){
    for(int y=y0;y<y0+h;y++){ if(y<0||y>=SCREEN_H)continue;
        for(int x=x0;x<x0+w;x++){ if(x<0||x>=SCREEN_W)continue; fb[y*SCREEN_W+x]=c; }
    }
}
static void draw_rounded_rect(u32 *fb,int x0,int y0,int w,int h,int r,u32 c){
    for(int y=0;y<h;y++) for(int x=0;x<w;x++){
        int dx=0,dy=0;
        if(x<r) dx=r-x; else if(x>=w-r) dx=x-(w-r-1);
        if(y<r) dy=r-y; else if(y>=h-r) dy=y-(h-r-1);
        if(dx>0&&dy>0&&dx*dx+dy*dy>r*r) continue;
        int px=x0+x,py=y0+y;
        if(px>=0&&px<SCREEN_W&&py>=0&&py<SCREEN_H) fb[py*SCREEN_W+px]=c;
    }
}
static void draw_rounded_border(u32 *fb,int x0,int y0,int w,int h,int r,u32 c){
    for(int y=0;y<h;y++) for(int x=0;x<w;x++){
        int dx=0,dy=0;
        if(x<r) dx=r-x; else if(x>=w-r) dx=x-(w-r-1);
        if(y<r) dy=r-y; else if(y>=h-r) dy=y-(h-r-1);
        if(dx>0&&dy>0){ int d=dx*dx+dy*dy; if(d>r*r||d<(r-2)*(r-2)) continue; }
        else { if(x>1&&x<w-2&&y>1&&y<h-2) continue; }
        int px=x0+x,py=y0+y;
        if(px>=0&&px<SCREEN_W&&py>=0&&py<SCREEN_H) fb[py*SCREEN_W+px]=c;
    }
}
static void draw_char(u32 *fb,int x,int y,char c,u32 col,int s){
    unsigned char uc=(unsigned char)c; if(uc<32||uc>126)return;
    const unsigned char *g=font8x8[uc];
    for(int row=0;row<8;row++){ unsigned char bits=g[row];
        for(int col2=0;col2<8;col2++) if(bits&(0x80>>col2)){
            for(int sy=0;sy<s;sy++) for(int sx=0;sx<s;sx++){
                int px=x+col2*s+sx,py=y+row*s+sy;
                if(px>=0&&px<SCREEN_W&&py>=0&&py<SCREEN_H) fb[py*SCREEN_W+px]=col;
            }
        }
    }
}
static int text_width(const char*s,int sc){return (int)strlen(s)*(8*sc+2)-2;}
static void draw_text(u32 *fb,int x,int y,const char*s,u32 col,int sc){
    int cx=x; while(*s){ draw_char(fb,cx,y,*s,col,sc); cx+=8*sc+2; s++; }
}
static void draw_text_cartoon(u32 *fb,int x,int y,const char*s,u32 col,int sc){
    draw_text(fb,x+sc,y+sc,s,0xFF001A33,sc);
    draw_text(fb,x-1,y,s,0xFF001A33,sc); draw_text(fb,x+1,y,s,0xFF001A33,sc);
    draw_text(fb,x,y-1,s,0xFF001A33,sc); draw_text(fb,x,y+1,s,0xFF001A33,sc);
    draw_text(fb,x,y,s,col,sc);
}

static void draw_warning(u32 *fb){
    draw_rect(fb,0,0,SCREEN_W,SCREEN_H,0xFF0A1A2E);
    draw_rounded_rect(fb,16,16,SCREEN_W-32,SCREEN_H-32,18,0xFF0D2038);
    draw_rounded_border(fb,16,16,SCREEN_W-32,SCREEN_H-32,18,0xFF1C3550);
    const char *t1="WARNING"; int s1=5;
    draw_text_cartoon(fb,(SCREEN_W-text_width(t1,s1))/2,70,t1,0xFFFF5555,s1);
    const char *lines[]={
        "Fast flashing colors may trigger seizures",
        "in people with photosensitive epilepsy.",
        "", "Use at your own risk.", "Do not use for long periods.",
        "", "Press A to continue, PLUS to exit."
    };
    int y=220;
    for(int i=0;i<7;i++){
        draw_text_cartoon(fb,(SCREEN_W-text_width(lines[i],2))/2,y,lines[i],0xFFFFFFFF,2);
        y+=56;
    }
}

static void draw_preview(u32 *fb,int x0,int y0,int w,int h,float t){
    const int cols=8; int pad=28; int col_w=(w-pad*2)/cols;
    int block_s=18, block_gap=8; int blocks=10;
    int total_h=blocks*(block_s+block_gap)-block_gap;
    int yy0=y0+(h-total_h)/2;
    u32 palette[5]={0xFF00A8FF,0xFFFFFFFF,0xFFFFD400,0xFFFF3B3B,0xFF9D00FF};
    for(int c=0;c<cols;c++){
        int cx=x0+pad+c*col_w+col_w/2-block_s/2;
        for(int r=0;r<blocks;r++){
            int idx=(r+c+(int)(t*3))%5;
            int cy=yy0+r*(block_s+block_gap);
            draw_rounded_rect(fb,cx,cy,block_s,block_s,4,palette[idx]);
        }
    }
}

#define SLIDER_MIN 5
#define SLIDER_MAX 60
#define SLIDER_X 340
#define SLIDER_Y 478
#define SLIDER_W 600
#define SLIDER_H 14
static int timer_min = 15;

static void draw_slider(u32 *fb){
    draw_rounded_rect(fb,SLIDER_X,SLIDER_Y,SLIDER_W,SLIDER_H,7,0xFF11263C);
    draw_rounded_border(fb,SLIDER_X,SLIDER_Y,SLIDER_W,SLIDER_H,7,0xFF233B54);
    int fill_w=(int)((float)(timer_min-SLIDER_MIN)/(SLIDER_MAX-SLIDER_MIN)*SLIDER_W);
    if(fill_w<8) fill_w=8;
    draw_rounded_rect(fb,SLIDER_X,SLIDER_Y,fill_w,SLIDER_H,7,0xFF4FC3F7);
    int knob_x=SLIDER_X+fill_w-12;
    draw_rounded_rect(fb,knob_x,SLIDER_Y-10,24,SLIDER_H+20,10,0xFFFFFFFF);
    char buf[64]; snprintf(buf,sizeof(buf),"TIMER: %d MIN",timer_min);
    draw_text_cartoon(fb,(SCREEN_W-text_width(buf,1))/2,SLIDER_Y-40,buf,0xFFFFFFFF,1);
}

#define MENU_BTN_Y 535
#define MENU_BTN_H 56
#define MENU_BTN_W ((SCREEN_W-80-40)/3)
#define MENU_BTN_X0 40
#define MENU_BTN_GAP 20

static void get_button_rect(int i,int *x,int *y,int *w,int *h){
    *x=MENU_BTN_X0+i*(MENU_BTN_W+MENU_BTN_GAP);
    *y=MENU_BTN_Y; *w=MENU_BTN_W; *h=MENU_BTN_H;
}

static void draw_main(u32 *fb,RunMode mode,int sel,float t){
    draw_rect(fb,0,0,SCREEN_W,SCREEN_H,0xFF0A1A2E);
    draw_rounded_rect(fb,16,16,SCREEN_W-32,SCREEN_H-32,18,0xFF0D2038);
    draw_rounded_border(fb,16,16,SCREEN_W-32,SCREEN_H-32,18,0xFF1C3550);
    const char *title="PIXEL FIXER"; int ts=3;
    draw_text_cartoon(fb,(SCREEN_W-text_width(title,ts))/2,30,title,0xFFFFFFFF,ts);
    draw_preview(fb,40,90,SCREEN_W-80,320,t);
    draw_text_cartoon(fb,40,430,"РЕЖИМ РАБОТЫ",0xFFFFFFFF,1);
    const char *labels[3]={"COLOR NOISE","FULL SCREEN","CUSTOM AREA"};
    for(int i=0;i<3;i++){
        int x,y,w,h; get_button_rect(i,&x,&y,&w,&h);
        bool s=(sel==i);
        draw_rounded_rect(fb,x,y,w,h,12,s?0xFF1B3A5C:0xFF11263C);
        draw_rounded_border(fb,x,y,w,h,12,s?0xFF4FC3F7:0xFF233B54);
        draw_text_cartoon(fb,x+(w-text_width(labels[i],1))/2,y+(h-8)/2,labels[i],0xFFFFFFFF,1);
    }
    draw_slider(fb);
    const char *hint="D-PAD / TOUCH: select   A: start   SLIDER: timer   PLUS: exit";
    draw_text_cartoon(fb,(SCREEN_W-text_width(hint,1))/2,SCREEN_H-36,hint,0xFFB8D4E8,1);
}

// --- Паттерны ---
static void fill_pat_rainbow(u32 *fb,int phase){
    static const u32 cols[6]={0xFFFF0000,0xFF00FF00,0xFF0000FF,0xFFFFFFFF,0xFF00FFFF,0xFFFF00FF};
    u32 c=cols[phase%6];
    for(u32 i=0;i<SCREEN_W*SCREEN_H;i++) fb[i]=c;
}
static void fill_pat_rgb(u32 *fb,int phase){
    static const u32 cols[4]={0xFFFF0000,0xFF00FF00,0xFF0000FF,0xFF000000};
    u32 c=cols[phase%4];
    for(u32 i=0;i<SCREEN_W*SCREEN_H;i++) fb[i]=c;
}
static void fill_pat_stripes_h(u32 *fb,int phase){
    static const u32 cols[2]={0xFFFFFFFF,0xFF000000};
    u32 c=cols[phase%2];
    for(int y=0;y<SCREEN_H;y++){
        if((y/8)%2==0){
            for(int x=0;x<SCREEN_W;x++) fb[y*SCREEN_W+x]=c;
        } else {
            for(int x=0;x<SCREEN_W;x++) fb[y*SCREEN_W+x]=0xFF000000;
        }
    }
}
static void fill_pat_stripes_v(u32 *fb,int phase){
    static const u32 cols[2]={0xFFFFFFFF,0xFF000000};
    u32 c=cols[phase%2];
    for(int y=0;y<SCREEN_H;y++){
        for(int x=0;x<SCREEN_W;x++){
            fb[y*SCREEN_W+x]=((x/8)%2==0)?c:0xFF000000;
        }
    }
}
static void fill_pat_small_noise(u32 *fb){
    const int b=4;
    for(int y=0;y<SCREEN_H;y+=b)for(int x=0;x<SCREEN_W;x+=b){
        u32 c=rng_next()|0xFF000000;
        for(int yy=y;yy<y+b&&yy<SCREEN_H;yy++)for(int xx=x;xx<x+b&&xx<SCREEN_W;xx++) fb[yy*SCREEN_W+xx]=c;
    }
}

static void run_color_noise(u32 *fb){
    const int b=12;
    for(int y=0;y<SCREEN_H;y+=b)for(int x=0;x<SCREEN_W;x+=b){
        u32 c=rng_next()|0xFF000000;
        for(int yy=y;yy<y+b&&yy<SCREEN_H;yy++)for(int xx=x;xx<x+b&&xx<SCREEN_W;xx++) fb[yy*SCREEN_W+xx]=c;
    }
}

static int ca_x=SCREEN_W/2-200, ca_y=SCREEN_H/2-150, ca_w=400, ca_h=300;
static void run_custom_area(u32 *fb,int phase,Pattern pat){
    // чёрный фон + сетка
    draw_rect(fb,0,0,SCREEN_W,SCREEN_H,0xFF000000);
    for(int y=0;y<SCREEN_H;y+=40)
        for(int x=0;x<SCREEN_W;x+=40)
            fb[y*SCREEN_W+x]=0xFF1A2A3A;

    // Паттерн рисуем ТОЛЬКО внутри области (ca_x, ca_y, ca_w, ca_h)
    static const u32 cols6[6]={0xFFFF0000,0xFF00FF00,0xFF0000FF,0xFFFFFFFF,0xFF00FFFF,0xFFFF00FF};
    static const u32 cols4[4]={0xFFFF0000,0xFF00FF00,0xFF0000FF,0xFF000000};
    static const u32 cols2[2]={0xFFFFFFFF,0xFF000000};

    if(pat==PAT_SMALL_NOISE){
        const int b=4;
        for(int y=ca_y;y<ca_y+ca_h;y+=b)
            for(int x=ca_x;x<ca_x+ca_w;x+=b){
                u32 c=rng_next()|0xFF000000;
                for(int yy=y;yy<y+b&&yy<ca_y+ca_h&&yy<SCREEN_H;yy++)
                    for(int xx=x;xx<x+b&&xx<ca_x+ca_w&&xx<SCREEN_W;xx++)
                        if(xx>=0&&xx<SCREEN_W&&yy>=0&&yy<SCREEN_H)
                            fb[yy*SCREEN_W+xx]=c;
            }
    } else {
        for(int y=ca_y;y<ca_y+ca_h;y++){
            if(y<0||y>=SCREEN_H) continue;
            for(int x=ca_x;x<ca_x+ca_w;x++){
                if(x<0||x>=SCREEN_W) continue;
                u32 c=0;
                if(pat==PAT_RGB_FIX)        c=cols4[phase%4];
                else if(pat==PAT_STRIPES_H) c=((y/8)%2==0)?cols2[phase%2]:0xFF000000;
                else if(pat==PAT_STRIPES_V) c=((x/8)%2==0)?cols2[phase%2]:0xFF000000;
                else                        c=cols6[phase%6]; // RAINBOW
                fb[y*SCREEN_W+x]=c;
            }
        }
    }

    // рамка области и координаты
    draw_rounded_border(fb,ca_x-3,ca_y-3,ca_w+6,ca_h+6,6,0xFF00FFAA);
    char buf[128];
    snprintf(buf,sizeof(buf),"X:%d Y:%d  %dx%d",ca_x,ca_y,ca_w,ca_h);
    draw_text_cartoon(fb,ca_x,ca_y-24,buf,0xFFFFFFFF,1);
}
static void draw_run_hud(u32 *fb,u64 remain_ticks,bool paused,Pattern pat){
    // Время в правом верхнем углу — только белый текст с тенью, без чёрной плашки
    int sec=(int)(remain_ticks/19200000ULL);
    char tb[64]; snprintf(tb,sizeof(tb),"%02d:%02d",sec/60,sec%60);
    int tw=text_width(tb,2);
    draw_text_cartoon(fb, SCREEN_W-tw-12, 12, tb, 0xFFFFFFFF, 2);

    if(paused){
        const char *p="PAUSED"; int pw=text_width(p,2);
        draw_text_cartoon(fb,(SCREEN_W-pw)/2,SCREEN_H/2-16,p,0xFFFFD400,2);
    }
    const char *phint="X: pattern   ZL/ZR: speed   Y: pause   B: stop";
    draw_text_cartoon(fb,(SCREEN_W-text_width(phint,1))/2,SCREEN_H-28,phint,0xFFCCCCCC,1);
    (void)pat;
}
int main(int argc,char**argv){
    (void)argc;(void)argv;
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    HidTouchScreenState touch_state={0}; hidInitializeTouchScreen();

    Framebuffer fb;
    if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),SCREEN_W,SCREEN_H,PIXEL_FORMAT_RGBA_8888,2))) return 1;
    framebufferMakeLinear(&fb);

    UiScreen ui=UI_WARNING; RunMode mode=MODE_COLOR_NOISE; int sel=0; u32 phase=0;
    Pattern pat=PAT_RAINBOW; int speed=60;
    u64 t0=armGetSystemTick(), run_start=0, run_limit=0, pause_acc=0;
    bool paused=false, touching=false, menu_touch_latched=false, slider_drag=false;
    int touch_dx=0, touch_dy=0;
    u64 last_active=armGetSystemTick();

    while(true){
        padUpdate(&pad);
        u64 kDown=padGetButtonsDown(&pad), kHeld=padGetButtons(&pad);
        if(kDown) last_active=armGetSystemTick();
        float t=(float)(armGetSystemTick()-t0)/19200000.0f;

        hidGetTouchScreenStates(&touch_state,1);
        bool now_touch=touch_state.count>0;
        int tx=now_touch?touch_state.touches[0].x:0, ty=now_touch?touch_state.touches[0].y:0;
        if(now_touch) last_active=armGetSystemTick();

        if(ui==UI_WARNING){
            if(kDown&HidNpadButton_A) ui=UI_MAIN;
            if(kDown&HidNpadButton_Plus) break;
            u32 st=0; u32 *fp=(u32*)framebufferBegin(&fb,&st);
            if(fp){ draw_warning(fp); framebufferEnd(&fb); }
        } else if(ui==UI_MAIN){
            if(kDown&HidNpadButton_Right) sel=(sel+1)%3;
            if(kDown&HidNpadButton_Left) sel=(sel+2)%3;
            if(kDown&HidNpadButton_L){ timer_min--; if(timer_min<SLIDER_MIN)timer_min=SLIDER_MIN; }
            if(kDown&HidNpadButton_R){ timer_min++; if(timer_min>SLIDER_MAX)timer_min=SLIDER_MAX; }
            if(kDown&HidNpadButton_A){
                mode=(RunMode)sel; ui=UI_RUN; phase=0; paused=false; pause_acc=0;
                run_start=armGetSystemTick(); run_limit=(u64)timer_min*60ULL*19200000ULL;
            }
            if(kDown&HidNpadButton_Plus) break;

            if(now_touch){
                bool over_slider=(ty>=SLIDER_Y-25 && ty<=SLIDER_Y+SLIDER_H+25 && tx>=SLIDER_X-20 && tx<=SLIDER_X+SLIDER_W+20);
                if(slider_drag || (over_slider && !menu_touch_latched)){
                    slider_drag=true; menu_touch_latched=true;
                    int rel=tx-SLIDER_X; if(rel<0)rel=0; if(rel>SLIDER_W)rel=SLIDER_W;
                    timer_min=SLIDER_MIN+(int)((float)rel/SLIDER_W*(SLIDER_MAX-SLIDER_MIN)+0.5f);
                } else if(!menu_touch_latched){
                    menu_touch_latched=true;
                    for(int i=0;i<3;i++){
                        int bx,by,bw,bh; get_button_rect(i,&bx,&by,&bw,&bh);
                        if(tx>=bx&&tx<bx+bw&&ty>=by&&ty<by+bh){
                            if(sel==i){
                                mode=(RunMode)sel; ui=UI_RUN; phase=0; paused=false; pause_acc=0;
                                run_start=armGetSystemTick(); run_limit=(u64)timer_min*60ULL*19200000ULL;
                            } else sel=i;
                            break;
                        }
                    }
                }
            } else { menu_touch_latched=false; slider_drag=false; }

            u32 st=0; u32 *fp=(u32*)framebufferBegin(&fb,&st);
            if(fp){ draw_main(fp,mode,sel,t); framebufferEnd(&fb); }
        } else {
            // Пауза и таймер
            if(kDown&HidNpadButton_Y){
                paused=!paused;
                if(paused) pause_acc += armGetSystemTick()-run_start;
                else run_start = armGetSystemTick() - (armGetSystemTick()-run_start);
            }
            if(kDown&HidNpadButton_X){
                pat=(Pattern)((pat+1)%5);
            }
            if(kDown&HidNpadButton_ZL){ speed-=10; if(speed<10)speed=10; }
            if(kDown&HidNpadButton_ZR){ speed+=10; if(speed>120)speed=120; }

            // Оставшееся время
            u64 elapsed = paused ? pause_acc : (armGetSystemTick()-run_start);
            if(!paused && elapsed>=run_limit){ ui=UI_MAIN; touching=false; continue; }
            u64 remain = run_limit>elapsed ? run_limit-elapsed : 0;

            if(kDown&(HidNpadButton_B|HidNpadButton_Plus)){ ui=UI_MAIN; touching=false; }

            if(mode==MODE_CUSTOM_AREA){
                // Пинч двумя пальцами
                if(touch_state.count>=2){
                    static int last_dist=0;
                    int dx=touch_state.touches[1].x-touch_state.touches[0].x;
                    int dy=touch_state.touches[1].y-touch_state.touches[0].y;
                    int dist=abs(dx)+abs(dy);
                    if(last_dist>0){
                        int diff=dist-last_dist;
                        ca_w+=diff; ca_h+=diff*3/4;
                        if(ca_w<100)ca_w=100; if(ca_h<100)ca_h=100;
                        if(ca_w>SCREEN_W)ca_w=SCREEN_W; if(ca_h>SCREEN_H)ca_h=SCREEN_H;
                    }
                    last_dist=dist;
                } else {
                    if(now_touch && touch_state.count==1){
                        if(!touching){
                            touching=true;
                            if(tx>=ca_x&&tx<ca_x+ca_w&&ty>=ca_y&&ty<ca_y+ca_h){ touch_dx=tx-ca_x; touch_dy=ty-ca_y; }
                            else { touch_dx=ca_w/2; touch_dy=ca_h/2; }
                        }
                        int nx=tx-touch_dx, ny=ty-touch_dy;
                        if(nx<0)nx=0; if(ny<0)ny=0;
                        if(nx+ca_w>SCREEN_W)nx=SCREEN_W-ca_w; if(ny+ca_h>SCREEN_H)ny=SCREEN_H-ca_h;
                        ca_x=nx; ca_y=ny;
                    } else touching=false;
                }
                int step=6;
                if(kHeld&HidNpadButton_Left) ca_x-=step;
                if(kHeld&HidNpadButton_Right) ca_x+=step;
                if(kHeld&HidNpadButton_Up) ca_y-=step;
                if(kHeld&HidNpadButton_Down) ca_y+=step;
                if(kHeld&HidNpadButton_L){ ca_w-=4; ca_h-=3; }
                if(kHeld&HidNpadButton_R){ ca_w+=4; ca_h+=3; }
                if(ca_w<100)ca_w=100; if(ca_h<100)ca_h=100;
                if(ca_x<0)ca_x=0; if(ca_y<0)ca_y=0;
                if(ca_x+ca_w>SCREEN_W)ca_x=SCREEN_W-ca_w; if(ca_y+ca_h>SCREEN_H)ca_y=SCREEN_H-ca_h;
                if(kDown&HidNpadButton_Y){ ca_x=SCREEN_W/2-ca_w/2; ca_y=SCREEN_H/2-ca_h/2; }
            }

            if(!paused){
                // скорость: чем меньше speed, тем медленнее фазовый сдвиг (при 60 кадрах в сек)
                static int frame_cnt=0;
                frame_cnt++;
                if(frame_cnt >= (60/speed)){ frame_cnt=0; phase++; }
                u32 st=0; u32 *fp=(u32*)framebufferBegin(&fb,&st);
                if(fp){
                    if(mode==MODE_COLOR_NOISE) run_color_noise(fp);
                    else if(mode==MODE_FULL_SCREEN) {
                        if(pat==PAT_RAINBOW) fill_pat_rainbow(fp,phase);
                        else if(pat==PAT_RGB_FIX) fill_pat_rgb(fp,phase);
                        else if(pat==PAT_STRIPES_H) fill_pat_stripes_h(fp,phase);
                        else if(pat==PAT_STRIPES_V) fill_pat_stripes_v(fp,phase);
                        else fill_pat_small_noise(fp);
                    } else run_custom_area(fp,phase,pat);
                    draw_run_hud(fp,remain,paused,pat);
                    framebufferEnd(&fb);
                }
            } else {
                // на паузе просто рисуем затемнение с HUD
                u32 st=0; u32 *fp=(u32*)framebufferBegin(&fb,&st);
                if(fp){ draw_rect(fp,0,0,SCREEN_W,SCREEN_H,0xFF000000); draw_run_hud(fp,remain,true,pat); framebufferEnd(&fb); }
            }
        }
        svcSleepThread(16000000ULL);
    }
    framebufferClose(&fb);
    return 0;
}