from pathlib import Path
s=Path("probe.c").read_text()
def replace(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new,1)
replace('#include <unistd.h>','#include <unistd.h>\n#include <time.h>\n#include <signal.h>\n#include <poll.h>\n#include <errno.h>')
replace('static int configured, closed;', '''static int configured, closed;
extern int watch_init(int,int);
extern int watch_frame(void);
extern int watch_finish(int);
extern void watch_gesture(int,int,int,int);
extern int watch_needs_frame(void);
static struct wl_surface* watch_surface;
static struct wl_seat* seat;
static struct wl_touch* touch;
static struct wl_pointer* pointer;
static int active_id=-1,tx,ty,px,py,pointer_inside;
static void td(void*d,struct wl_touch*t,uint32_t serial,uint32_t time,struct wl_surface*s,int32_t id,wl_fixed_t x,wl_fixed_t y){
    if(s==watch_surface&&active_id<0){active_id=id;tx=wl_fixed_to_int(x);ty=wl_fixed_to_int(y);watch_gesture(0,tx,ty,1);}
}
static void tu(void*d,struct wl_touch*t,uint32_t serial,uint32_t time,int32_t id){if(id==active_id){watch_gesture(2,tx,ty,1);active_id=-1;}}
static void tm(void*d,struct wl_touch*t,uint32_t time,int32_t id,wl_fixed_t x,wl_fixed_t y){if(id==active_id){tx=wl_fixed_to_int(x);ty=wl_fixed_to_int(y);watch_gesture(1,tx,ty,1);}}
static void tf(void*d,struct wl_touch*t){}
static void tc(void*d,struct wl_touch*t){watch_gesture(3,tx,ty,1);active_id=-1;}
static const struct wl_touch_listener touch_listener={.down=td,.up=tu,.motion=tm,.frame=tf,.cancel=tc};
static void pe(void*d,struct wl_pointer*p,uint32_t serial,struct wl_surface*s,wl_fixed_t x,wl_fixed_t y){pointer_inside=s==watch_surface;px=wl_fixed_to_int(x);py=wl_fixed_to_int(y);}
static void pl(void*d,struct wl_pointer*p,uint32_t serial,struct wl_surface*s){pointer_inside=0;watch_gesture(3,px,py,2);}
static void pm(void*d,struct wl_pointer*p,uint32_t time,wl_fixed_t x,wl_fixed_t y){px=wl_fixed_to_int(x);py=wl_fixed_to_int(y);if(pointer_inside)watch_gesture(1,px,py,2);}
static void pb(void*d,struct wl_pointer*p,uint32_t serial,uint32_t time,uint32_t button,uint32_t state){if(pointer_inside&&button==0x110)watch_gesture(state==WL_POINTER_BUTTON_STATE_PRESSED?0:2,px,py,2);}
static void pa(void*d,struct wl_pointer*p,uint32_t time,uint32_t axis,wl_fixed_t value){}
static const struct wl_pointer_listener pointer_listener={.enter=pe,.leave=pl,.motion=pm,.button=pb,.axis=pa};
static void caps(void*d,struct wl_seat*s,uint32_t c){
    printf("SEAT_CAPS=0x%x\\n",c);
    if((c&WL_SEAT_CAPABILITY_TOUCH)&&!touch){touch=wl_seat_get_touch(s);wl_touch_add_listener(touch,&touch_listener,NULL);puts("WAYLAND_TOUCH=AVAILABLE");}
    if(!(c&WL_SEAT_CAPABILITY_TOUCH)&&touch){watch_gesture(3,tx,ty,1);wl_touch_destroy(touch);touch=NULL;active_id=-1;}
    // Prefer actual touch to avoid duplicate synthesized mouse events.
    if((c&WL_SEAT_CAPABILITY_POINTER)&&!(c&WL_SEAT_CAPABILITY_TOUCH)&&!pointer){pointer=wl_seat_get_pointer(s);wl_pointer_add_listener(pointer,&pointer_listener,NULL);puts("WAYLAND_POINTER=AVAILABLE");}
    if(pointer&&(!(c&WL_SEAT_CAPABILITY_POINTER)||(c&WL_SEAT_CAPABILITY_TOUCH))){wl_pointer_destroy(pointer);pointer=NULL;pointer_inside=0;}
}
static const struct wl_seat_listener seat_listener={.capabilities=caps};
static long long monotonic_ms(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return (long long)ts.tv_sec*1000+ts.tv_nsec/1000000;}
static struct wl_callback* framecb;
static void frame_done(void*d,struct wl_callback*c,uint32_t time){wl_callback_destroy(c);framecb=NULL;}
static const struct wl_callback_listener frame_listener={.done=frame_done};
static int pump(struct wl_display*d,int timeout_ms){
    while(wl_display_prepare_read(d)!=0)if(wl_display_dispatch_pending(d)<0)return -1;
    int flushed=wl_display_flush(d);
    if(flushed<0&&errno!=EAGAIN){wl_display_cancel_read(d);return -1;}
    struct pollfd p={wl_display_get_fd(d),POLLIN|(flushed<0?POLLOUT:0),0};
    int ret=poll(&p,1,timeout_ms);
    if(ret>0&&(p.revents&POLLIN)){
        if(wl_display_read_events(d)<0)return -1;
    }else wl_display_cancel_read(d);
    if(ret<0&&errno!=EINTR)return -1;
    if(ret>0&&(p.revents&(POLLERR|POLLHUP|POLLNVAL)))return -1;
    return wl_display_dispatch_pending(d);
}
static volatile sig_atomic_t interrupted;
static void stop(int sig){(void)sig;interrupted=1;}
''')
replace('else if(!strcmp(i,"xdg_wm_base"))','else if(!strcmp(i,"wl_seat")&&!seat){seat=wl_registry_bind(r,n,&wl_seat_interface,1);wl_seat_add_listener(seat,&seat_listener,NULL);}else if(!strcmp(i,"xdg_wm_base"))')
replace('puts("DORY-STAGE20A-GPU-BOOTSTRAP");','puts("DORY-STAGE20F-FLUID-UI");signal(SIGINT,stop);signal(SIGTERM,stop);')
replace('struct wl_surface*s=wl_compositor_create_surface(comp);','struct wl_surface*s=wl_compositor_create_surface(comp);watch_surface=s;')
s=s.replace('Dory GPU Stage 20A','Dory Fluid Stage 20F')
start=s.index('GLuint vs=shader(GL_VERTEX_SHADER,')
end=s.index('printf("EGL_SWAP_COUNT=%d\\n",frames);',start)
s=s[:start]+'''EGLint width=0,height=0;EGL_CHECK(eglQuerySurface(ed,es,EGL_WIDTH,&width));EGL_CHECK(eglQuerySurface(ed,es,EGL_HEIGHT,&height));
printf("SURFACE_SIZE=%dx%d\\n",width,height);
if(!adreno||watch_init(width,height))return 1;
int frames=0;
long long deadline=monotonic_ms()+60000;
puts("WATCH_TEST_SECONDS=60");
puts("FRAME_PACING=WAYLAND_CALLBACK");
while(!closed&&!interrupted&&monotonic_ms()<deadline){
    if(wl_display_dispatch_pending(d)<0)return 1;
    if(closed||interrupted)break;
    if(!framecb&&watch_needs_frame()){
        if(watch_frame())return 1;
        framecb=wl_surface_frame(s);if(!framecb)return 1;
        wl_callback_add_listener(framecb,&frame_listener,NULL);
        EGL_CHECK(eglSwapBuffers(ed,es));frames++;
    }
    if(pump(d,100)<0)return 1;
}
if(framecb){wl_callback_destroy(framecb);framecb=NULL;}
int result=watch_finish(frames);
'''+s[end:]
replace('puts("STAGE20A_DONE");return adreno&&frames==120?0:3;','return result;')
Path("stage20f/generated_probe.c").write_text(s)
