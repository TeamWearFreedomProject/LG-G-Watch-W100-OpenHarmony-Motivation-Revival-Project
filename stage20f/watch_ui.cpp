// Stage 20E: custom watch UI on the verified ArkUI BaseGfxEngine subset.
#include "../stage20d/gpu_backend.cpp"
#include <ctime>
#include <cstring>
#include "font_data.h"
namespace {
GLuint smallTex[95]={},largeTex[11]={};
int screen=0,visits=1,touchCount=0,pointerCount=0,tz=9,swaps=0;
bool ready=false,uiVerified=false;
long long transition=0;
GLuint pages[3]={};
float position=0,animStart=0,animEnd=0;
bool animating=false,held=false,dragging=false,dirty=true,cacheDirty=true;
int sx=0,sy=0,cx=0,cy=0,gestureSource=0,swipeCount=0,dragFrames=0,moveCount=0,animationFrames=0;
long long pressTime=0,lastFrameMs=0,activeGapSum=0,activeGapMax=0;
int activeGapCount=0;
bool prevActive=false;
time_t cachedMinute=-1;

long long nowms(){struct timespec t{};clock_gettime(CLOCK_MONOTONIC,&t);return (long long)t.tv_sec*1000+t.tv_nsec/1000000;}
ColorType rgb(int r,int g,int b){return Color::GetColorFromRGB(r,g,b);}
void box(int x,int y,int w,int h,ColorType color,int radius=0){
    Style s;s.bgColor_=color;s.bgOpa_=255;s.borderRadius_=radius;s.borderWidth_=0;
    BaseGfxEngine::GetInstance()->DrawRect(target,Rect(x,y,x+w-1,y+h-1),Rect(0,0,279,279),s,255);
}
void textAt(int x,int y,const char*str,ColorType c,bool big=false){
    int cw=big?BIG_W:SMALL_W,ch=big?BIG_H:SMALL_H;
    for(;*str;str++,x+=cw){
        unsigned char k=*str;
        GLuint tex=0;
        if(big){int idx=k==':'?10:k-'0';if(idx>=0&&idx<11)tex=largeTex[idx];}
        else if(k>=32&&k<=126)tex=smallTex[k-32];
        if(tex)quad(x,y,cw,ch,c,1,0,2,tex);
    }
}
void centered(int y,const char*s,ColorType c,bool big=false){textAt((280-(int)strlen(s)*(big?BIG_W:SMALL_W))/2,y,s,c,big);}
int readnum(const char*path){FILE*f=fopen(path,"r");if(!f)return -1;int n=-1;if(fscanf(f,"%d",&n)!=1)n=-1;fclose(f);return n;}
int battery=-1,mem=-1;long long lastPoll=-10000;
void sensors(long long ms){
    if(ms-lastPoll<5000)return;lastPoll=ms;
    battery=readnum("/sys/class/power_supply/battery/capacity");if(battery<0||battery>100)battery=-1;
    FILE*f=fopen("/proc/meminfo","r");mem=-1;if(f){char line[128];while(fgets(line,sizeof line,f)){int n;if(sscanf(line,"MemAvailable: %d kB",&n)==1){mem=n/1024;break;}}fclose(f);}
}
void button(int x,int y,int w,int h,const char*s){
    box(x,y,w,h,rgb(42,46,52),15);
    textAt(x+(w-(int)strlen(s)*SMALL_W)/2,y+(h-SMALL_H)/2,s,Color::White());
}
void snap(int next){
    next=std::max(0,std::min(2,next));
    if(next!=screen){screen=next;visits|=1<<screen;printf("UI_SCREEN=%s\n",screen==0?"CLOCK":screen==1?"APPS":"SETTINGS");}
    animStart=position;animEnd=(float)next;transition=nowms();
    animating=std::fabs(animEnd-animStart)>0.001f;dirty=true;
    if(!animating)position=animEnd;
}
void navigate(int next){snap(next);}
void tick(long long ms){
    if(!animating)return;
    int dt=(int)std::max(0LL,std::min(240LL,ms-transition));
    float p=OHOS::EasingEquation::CubicEaseInOut(0,1000,dt,240)/1000.f;
    position=animStart+(animEnd-animStart)*p;
    if(dt>=240){position=animEnd;animating=false;puts("UI_ANIMATION_DONE");}
    dirty=true;
}

}
static void tap(int x,int y,int source){
    if(!ready||x<0||x>=280||y<0||y>=280)return;
    if(source==1)touchCount++;else pointerCount++;
    printf("UI_INPUT=%s X=%d Y=%d\n",source==1?"TOUCH":"POINTER",x,y);
    if(screen==0){
        if(y>=195&&y<251){if(x>=15&&x<135)navigate(1);else if(x>=145&&x<265)navigate(2);}
    }else if(y>=224&&y<276){navigate(0);}
    else if(screen==1&&x>=20&&x<260){
        if(y>=66&&y<126)navigate(0);else if(y>=138&&y<198)navigate(2);
    }else if(screen==2&&x>=20&&x<260&&y>=142&&y<202){
        tz=tz==9?0:9;cacheDirty=true;dirty=true;printf("UI_TIMEZONE=%s\n",tz==9?"JST":"UTC");
    }
}
extern "C" void watch_gesture(int phase,int x,int y,int source){
    if(!ready)return;
    if(phase==0){
        // Ignore new gestures during the short snap; avoids grabbing the wrong page.
        if(held||animating||x<0||x>=280||y<0||y>=280)return;
        held=true;dragging=false;sx=cx=x;sy=cy=y;gestureSource=source;pressTime=nowms();dirty=true;
        return;
    }
    if(!held||source!=gestureSource)return;
    if(phase==3){held=false;dragging=false;snap(screen);return;}
    cx=x;cy=y;
    int dx=x-sx,dy=y-sy;
    if(phase==1){
        moveCount++;
        if(!dragging&&std::abs(dx)>=8&&std::abs(dx)>std::abs(dy))dragging=true;
        if(dragging)position=std::max(0.f,std::min(2.f,screen-dx/280.f));
        dirty=true;return;
    }
    if(phase==2){
        held=false;dirty=true;
        if(dragging){
            dragging=false;
            int next=screen;
            if(std::abs(dx)>=55&&std::abs(dx)>std::abs(dy))next=std::max(0,std::min(2,screen+(dx<0?1:-1)));
            if(next!=screen){swipeCount++;if(source==1)touchCount++;else pointerCount++;printf("UI_SWIPE=%s DX=%d\n",dx<0?"LEFT":"RIGHT",dx);}
            snap(next);
        }else if(std::abs(dx)<12&&std::abs(dy)<12)tap(x,y,source);
    }
}
extern "C" int watch_init(int w,int h){
    if(dory_backend_init(w,h)||dory_backend_frame(0))return 1;
    for(int i=0;i<95;i++)smallTex[i]=texture(SMALL_W,SMALL_H,GL_ALPHA,small_font[i]);
    for(int i=0;i<11;i++)largeTex[i]=texture(BIG_W,BIG_H,GL_ALPHA,big_font[i]);
    for(int i=0;i<3;i++)pages[i]=texture(W,H,GL_RGBA,nullptr);
    if(!glok("font-and-page-cache"))return 1;
    ready=true;transition=nowms();puts("UI_FONT_CACHE=PASS");puts("UI_SCREEN=CLOCK");return 0;
}
namespace {
void renderPage(int page){
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,pages[page],0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){fail("page-fbo");return;}
    glViewport(0,0,W,H);glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);
    glClearColor(16/255.f,17/255.f,20/255.f,1);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    ColorType white=Color::White(),muted=rgb(160,167,175),accent=rgb(115,212,219);
    char bat[24];if(battery<0)strcpy(bat,"BAT --");else snprintf(bat,sizeof bat,"BAT %d%%",battery);
    if(page==0){
        textAt(16,14,"OpenHarmony",muted);textAt(280-16-(int)strlen(bat)*SMALL_W,14,bat,muted);
        time_t sec=time(nullptr)+tz*3600;struct tm tm{};gmtime_r(&sec,&tm);
        char timebuf[16],datebuf[32];snprintf(timebuf,sizeof timebuf,"%02d:%02d",tm.tm_hour,tm.tm_min);
        strftime(datebuf,sizeof datebuf,"%a  %b %d",&tm);
        centered(77,timebuf,white,true);centered(143,datebuf,muted);centered(166,tz==9?"JST":"UTC",accent);
        button(15,195,120,56,"APPS");button(145,195,120,56,"SETTINGS");
    }else if(page==1){
        centered(14,"APPS",white);button(20,66,240,60,"CLOCK");button(20,138,240,60,"SETTINGS");button(20,224,240,48,"HOME");
    }else{
        centered(14,"SETTINGS",white);
        textAt(20,55,bat,white);
        char ram[32];if(mem<0)strcpy(ram,"RAM AVAILABLE --");else snprintf(ram,sizeof ram,"RAM FREE %d MB",mem);
        textAt(20,86,ram,muted);textAt(20,112,"ADRENO 305 / GLES",muted);
        button(20,142,240,60,tz==9?"TIME: JST":"TIME: UTC");button(20,224,240,48,"HOME");
    }

}
}
extern "C" int watch_needs_frame(){
    long long ms=nowms();
    if(ms-lastPoll>=5000){int oldBat=battery,oldMem=mem;sensors(ms);if(oldBat!=battery||oldMem!=mem)cacheDirty=true;}
    if(time(nullptr)/60!=cachedMinute)cacheDirty=true;
    return dirty||cacheDirty||animating;
}
extern "C" int watch_frame(){
    long long ms=nowms();
    bool active=animating||dragging;
    if(active&&prevActive&&lastFrameMs){
        long long gap=ms-lastFrameMs;
        if(gap>0){activeGapSum+=gap;activeGapCount++;activeGapMax=std::max(activeGapMax,gap);}
    }
    prevActive=active;lastFrameMs=ms;
    if(animating)animationFrames++;
    if(dragging)dragFrames++;
    tick(ms);
    if(cacheDirty){
        for(int i=0;i<3;i++)renderPage(i);
        cachedMinute=time(nullptr)/60;cacheDirty=false;
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,layerTex,0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,W,H);
    glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glClearColor(16/255.f,17/255.f,20/255.f,1);glClear(GL_COLOR_BUFFER_BIT);
    for(int i=0;i<3;i++){
        float offset=(i-position)*280.f;
        if(offset>-280.f&&offset<280.f)quad(offset,0,280,280,Color::White(),1,0,1,pages[i],true);
    }
    if(held&&!dragging&&std::abs(cx-sx)<12&&std::abs(cy-sy)<12){
        // Subtle, immediate touch-down highlight; no per-glyph rebuild.
        glEnable(GL_BLEND);
        quad(cx-13,cy-13,26,26,Color::White(),0.22f,13);
        glDisable(GL_BLEND);
    }
    if(!uiVerified){pixel("FLUID_UI_PRESENT",2,2,16,17,20);uiVerified=!failed;}
    glok("fluid-frame");swaps++;dirty=false;return failed?1:0;
}
extern "C" int watch_finish(int frames){
    ready=false;glDeleteTextures(3,pages);glDeleteTextures(95,smallTex);glDeleteTextures(11,largeTex);dory_backend_destroy();
    printf("WATCH_FRAMES=%d\nTOUCH_COUNT=%d\nPOINTER_COUNT=%d\nSCREENS_VISITED=0x%x\n",frames,touchCount,pointerCount,visits);
    printf("SWIPE_COUNT=%d\nTOUCH_MOTION_EVENTS=%d\nDRAG_FRAMES=%d\nANIMATION_FRAMES=%d\n",swipeCount,moveCount,dragFrames,animationFrames);
    if(activeGapCount&&activeGapSum)printf("ACTIVE_FRAME_FPS=%.2f SAMPLES=%d MAX_GAP_MS=%lld\n",1000.0*activeGapCount/activeGapSum,activeGapCount,activeGapMax);
    else puts("ACTIVE_FRAME_FPS=UNMEASURED");
    if(failed||!uiVerified||frames<1){puts("STAGE20F_FAIL");return 1;}
    puts("FLUID_RENDER=PASS");
    if(touchCount>0&&visits==7&&swipeCount>0&&dragFrames>0&&animationFrames>0){puts("SWIPE_RENDER=PASS");puts("STAGE20F_PASS");return 0;}
    puts("STAGE20F_PARTIAL");return 2;
}
