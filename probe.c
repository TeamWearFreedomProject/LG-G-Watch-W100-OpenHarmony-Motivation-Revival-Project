#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include "xdg-shell-client-protocol.h"
static struct wl_compositor *comp;
static struct wl_shell *shell;
static struct xdg_wm_base *wm;
static int configured, closed;
static void wm_ping(void *d, struct xdg_wm_base *w, uint32_t s){(void)d;xdg_wm_base_pong(w,s);}
static const struct xdg_wm_base_listener wml={.ping=wm_ping};
static void reg(void *d,struct wl_registry *r,uint32_t n,const char *i,uint32_t v){(void)d;(void)v;printf("WAYLAND_GLOBAL=%s\n",i);if(!strcmp(i,"wl_compositor"))comp=wl_registry_bind(r,n,&wl_compositor_interface,1);else if(!strcmp(i,"wl_shell"))shell=wl_registry_bind(r,n,&wl_shell_interface,1);else if(!strcmp(i,"xdg_wm_base")){wm=wl_registry_bind(r,n,&xdg_wm_base_interface,1);xdg_wm_base_add_listener(wm,&wml,NULL);}}
static void removed(void*d,struct wl_registry*r,uint32_t n){(void)d;(void)r;(void)n;}
static const struct wl_registry_listener rl={reg,removed};
static void configure(void*d,struct xdg_surface*s,uint32_t serial){(void)d;xdg_surface_ack_configure(s,serial);configured=1;}
static const struct xdg_surface_listener xsl={configure};
static void topconf(void*d,struct xdg_toplevel*t,int32_t w,int32_t h,struct wl_array*a){(void)d;(void)t;(void)w;(void)h;(void)a;}
static void topclose(void*d,struct xdg_toplevel*t){(void)d;(void)t;closed=1;}
static const struct xdg_toplevel_listener tl={.configure=topconf,.close=topclose};
static void sping(void*d,struct wl_shell_surface*s,uint32_t n){(void)d;wl_shell_surface_pong(s,n);}
static void sconf(void*d,struct wl_shell_surface*s,uint32_t e,int32_t w,int32_t h){(void)d;(void)s;(void)e;(void)w;(void)h;}
static void popup(void*d,struct wl_shell_surface*s){(void)d;(void)s;}
static const struct wl_shell_surface_listener sl={sping,sconf,popup};
static GLuint shader(GLenum type,const char*src){GLuint s=glCreateShader(type);glShaderSource(s,1,&src,NULL);glCompileShader(s);GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[512]={0};glGetShaderInfoLog(s,sizeof log,NULL,log);printf("SHADER_FAIL=%s\n",log);return 0;}return s;}
#define EGL_CHECK(x) do{if(!(x)){printf("FAIL=%s EGL_ERROR=0x%x\n",#x,eglGetError());return 1;}}while(0)
int main(void){setvbuf(stdout,NULL,_IONBF,0);puts("DORY-STAGE20A-GPU-BOOTSTRAP");struct wl_display*d=wl_display_connect(NULL);if(!d){puts("WAYLAND_CONNECT=FAIL");return 1;}puts("WAYLAND_CONNECT=PASS");struct wl_registry*r=wl_display_get_registry(d);wl_registry_add_listener(r,&rl,NULL);if(wl_display_roundtrip(d)<0||!comp){puts("COMPOSITOR=FAIL");return 1;}struct wl_surface*s=wl_compositor_create_surface(comp);struct xdg_surface*xs=NULL;struct xdg_toplevel*top=NULL;struct wl_shell_surface*ss=NULL;
if(wm){puts("SHELL=xdg_wm_base");xs=xdg_wm_base_get_xdg_surface(wm,s);xdg_surface_add_listener(xs,&xsl,NULL);top=xdg_surface_get_toplevel(xs);xdg_toplevel_add_listener(top,&tl,NULL);xdg_toplevel_set_title(top,"Dory GPU Stage 20A");xdg_toplevel_set_fullscreen(top,NULL);wl_surface_commit(s);while(!configured&&!closed)if(wl_display_dispatch(d)<0)return 1;if(closed)return 1;}else if(shell){puts("SHELL=wl_shell");ss=wl_shell_get_shell_surface(shell,s);wl_shell_surface_add_listener(ss,&sl,NULL);wl_shell_surface_set_title(ss,"Dory GPU Stage 20A");wl_shell_surface_set_toplevel(ss);}else{puts("SHELL=UNSUPPORTED");return 2;}
struct wl_egl_window*w=wl_egl_window_create(s,280,280);if(!w)return 1;EGLDisplay ed=eglGetDisplay((EGLNativeDisplayType)d);EGL_CHECK(ed!=EGL_NO_DISPLAY);EGLint major,minor;EGL_CHECK(eglInitialize(ed,&major,&minor));printf("EGL_INITIALIZE=PASS %d.%d\n",major,minor);EGL_CHECK(eglBindAPI(EGL_OPENGL_ES_API));const EGLint attr[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};EGLConfig cfg;EGLint count=0;EGL_CHECK(eglChooseConfig(ed,attr,&cfg,1,&count)&&count>0);const EGLint ctxattr[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};EGLContext ctx=eglCreateContext(ed,cfg,EGL_NO_CONTEXT,ctxattr);EGL_CHECK(ctx!=EGL_NO_CONTEXT);EGLSurface es=eglCreateWindowSurface(ed,cfg,(EGLNativeWindowType)w,NULL);EGL_CHECK(es!=EGL_NO_SURFACE);EGL_CHECK(eglMakeCurrent(ed,es,es,ctx));puts("EGL_CONTEXT=PASS");const char*renderer=(const char*)glGetString(GL_RENDERER);const char*vendor=(const char*)glGetString(GL_VENDOR);const char*version=(const char*)glGetString(GL_VERSION);printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\n",vendor?vendor:"NULL",renderer?renderer:"NULL",version?version:"NULL");int adreno=renderer&&(strstr(renderer,"Adreno")||strstr(renderer,"ADRENO"));printf("ADRENO_RENDERER=%s\n",adreno?"PASS":"UNCONFIRMED");
GLuint vs=shader(GL_VERTEX_SHADER,"attribute vec2 p; void main(){gl_Position=vec4(p,0.,1.);}");GLuint fs=shader(GL_FRAGMENT_SHADER,"precision mediump float; void main(){gl_FragColor=vec4(1.,0.,0.,1.);}");if(!vs||!fs)return 1;GLuint p=glCreateProgram();glAttachShader(p,vs);glAttachShader(p,fs);glBindAttribLocation(p,0,"p");glLinkProgram(p);GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){puts("PROGRAM_LINK=FAIL");return 1;}glUseProgram(p);const GLfloat verts[]={-0.7f,-0.7f,0.7f,-0.7f,0.0f,0.7f};glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,verts);glEnableVertexAttribArray(0);EGLint width=280,height=280;EGL_CHECK(eglQuerySurface(ed,es,EGL_WIDTH,&width));EGL_CHECK(eglQuerySurface(ed,es,EGL_HEIGHT,&height));if(width<2||height<2)return 1;glViewport(0,0,width,height);int frames=0;
for(int i=0;i<120&&!closed;i++){if(wl_display_dispatch_pending(d)<0)return 1;glClearColor(0.,0.,(i%60)/100.f+0.25f,1.);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,3);if(i==0){unsigned char px[4]={0};glReadPixels(width/2,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);GLenum err=glGetError();printf("PIXEL_RGBA=%u,%u,%u,%u GL_ERROR=0x%x\n",px[0],px[1],px[2],px[3],err);if(err!=GL_NO_ERROR||px[0]<200||px[1]>40||px[2]>40){puts("GPU_READBACK=FAIL");return 1;}puts("GPU_READBACK=PASS");}EGL_CHECK(eglSwapBuffers(ed,es));frames++;if(i%30==0)printf("SWAP_COUNT=%d\n",frames);usleep(33000);}
printf("EGL_SWAP_COUNT=%d\n",frames);puts("PHYSICAL_PRESENT=USER_VERIFY");eglMakeCurrent(ed,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroySurface(ed,es);eglDestroyContext(ed,ctx);eglTerminate(ed);wl_egl_window_destroy(w);if(top)xdg_toplevel_destroy(top);if(xs)xdg_surface_destroy(xs);if(ss)wl_shell_surface_destroy(ss);wl_surface_destroy(s);wl_display_disconnect(d);puts("STAGE20A_DONE");return adreno&&frames==120?0:3;}
