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
void navigate(int next){if(next==screen)return;screen=next;visits|=1<<screen;transition=nowms();printf("UI_SCREEN=%s\n",screen==0?"CLOCK":screen==1?"APPS":"SETTINGS");}
}
extern "C" void watch_input(int x,int y,int source){
    if(!ready||x<0||x>=280||y<0||y>=280)return;
    if(source==1)touchCount++;else pointerCount++;
    printf("UI_INPUT=%s X=%d Y=%d\n",source==1?"TOUCH":"POINTER",x,y);
    if(screen==0){
        if(y>=195&&y<251){if(x>=15&&x<135)navigate(1);else if(x>=145&&x<265)navigate(2);}
    }else if(y>=224&&y<276){navigate(0);}
    else if(screen==1&&x>=20&&x<260){
        if(y>=66&&y<126)navigate(0);else if(y>=138&&y<198)navigate(2);
    }else if(screen==2&&x>=20&&x<260&&y>=142&&y<202){
        tz=tz==9?0:9;printf("UI_TIMEZONE=%s\n",tz==9?"JST":"UTC");
    }
}
extern "C" int watch_init(int w,int h){
    if(dory_backend_init(w,h)||dory_backend_frame(0))return 1;
    for(int i=0;i<95;i++)smallTex[i]=texture(SMALL_W,SMALL_H,GL_ALPHA,small_font[i]);
    for(int i=0;i<11;i++)largeTex[i]=texture(BIG_W,BIG_H,GL_ALPHA,big_font[i]);
    if(!glok("font-cache"))return 1;
    ready=true;transition=nowms();puts("UI_FONT_CACHE=PASS");puts("UI_SCREEN=CLOCK");return 0;
}
extern "C" int watch_frame(){
    const long long ms=nowms();sensors(ms);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,W,H);glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);
    glClearColor(16/255.f,17/255.f,20/255.f,1);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    ColorType white=Color::White(),muted=rgb(160,167,175),accent=rgb(115,212,219);
    char bat[24];if(battery<0)strcpy(bat,"BAT --");else snprintf(bat,sizeof bat,"BAT %d%%",battery);
    if(screen==0){
        textAt(16,14,"OpenHarmony",muted);textAt(280-16-(int)strlen(bat)*SMALL_W,14,bat,muted);
        time_t sec=time(nullptr)+tz*3600;struct tm tm{};gmtime_r(&sec,&tm);
        char timebuf[16],datebuf[32];snprintf(timebuf,sizeof timebuf,"%02d:%02d",tm.tm_hour,tm.tm_min);
        strftime(datebuf,sizeof datebuf,"%a  %b %d",&tm);
        centered(77,timebuf,white,true);centered(143,datebuf,muted);centered(166,tz==9?"JST":"UTC",accent);
        button(15,195,120,56,"APPS");button(145,195,120,56,"SETTINGS");
    }else if(screen==1){
        centered(14,"APPS",white);button(20,66,240,60,"CLOCK");button(20,138,240,60,"SETTINGS");button(20,224,240,48,"HOME");
    }else{
        centered(14,"SETTINGS",white);
        textAt(20,55,bat,white);
        char ram[32];if(mem<0)strcpy(ram,"RAM AVAILABLE --");else snprintf(ram,sizeof ram,"RAM FREE %d MB",mem);
        textAt(20,86,ram,muted);textAt(20,112,"ADRENO 305 / GLES",muted);
        button(20,142,240,60,tz==9?"TIME: JST":"TIME: UTC");button(20,224,240,48,"HOME");
    }
    int elapsed=(int)std::min(300LL,std::max(0LL,ms-transition));
    int progress=OHOS::EasingEquation::CubicEaseInOut(0,240,elapsed,300);
    if(progress>0)box(20,263+(screen!=0?13:0),progress,3,accent,1);
    if(!uiVerified){pixel("WATCH_UI_BACKGROUND",2,2,16,17,20);uiVerified=!failed;}
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,W,H);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    quad(0,0,W,H,white,1,0,1,layerTex,true);
    if(swaps==0)pixel("WATCH_UI_PRESENT",2,2,16,17,20);
    glok("watch-frame");swaps++;return failed?1:0;
}
extern "C" int watch_finish(int frames){
    ready=false;glDeleteTextures(95,smallTex);glDeleteTextures(11,largeTex);dory_backend_destroy();
    printf("WATCH_FRAMES=%d\nTOUCH_COUNT=%d\nPOINTER_COUNT=%d\nSCREENS_VISITED=0x%x\n",frames,touchCount,pointerCount,visits);
    if(failed||!uiVerified||frames<1){puts("STAGE20E_FAIL");return 1;}
    puts("WATCH_RENDER=PASS");
    if(touchCount>0&&visits==7){puts("TOUCH_NAVIGATION=PASS");puts("STAGE20E_PASS");return 0;}
    if(pointerCount>0&&visits==7)puts("POINTER_NAVIGATION=PASS");
    puts("TOUCH_NAVIGATION=USER_VERIFY");puts("STAGE20E_PARTIAL");return 2;
}
