// Stage 20D: limited ArkUI BaseGfxEngine implementation backed by GLES2.
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <GLES2/gl2.h>
#include "engines/gfx/gfx_engine_manager.h"
#include "animator/easing_equation.h"
using namespace OHOS;
extern "C" int oh_easing_selftest();
extern "C" float oh_animation_offset(int);
namespace {
GLuint program=0, layerTex=0, fbo=0;
GLint aPos=-1,aUV=-1,uColor=-1,uSize=-1,uRadius=-1,uMode=-1,uFlip=-1,uTex=-1;
int W=280,H=280;
bool failed=false;
BufferInfo target{};
GLuint compile(GLenum type,const char*src){
    GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);
    GLint ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[1024]={};glGetShaderInfoLog(s,sizeof(log),nullptr,log);std::printf("SHADER_FAIL=%s\n",log);glDeleteShader(s);return 0;}return s;
}
void fail(const char*name){std::printf("UNSUPPORTED_OR_INVALID=%s\n",name);failed=true;}
bool glok(const char*name){GLenum e=glGetError();if(e!=GL_NO_ERROR){std::printf("GL_FAIL=%s 0x%x\n",name,e);failed=true;return false;}return true;}
GLuint texture(int w,int h,GLenum fmt,const void*data){
    GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,fmt,w,h,0,fmt,GL_UNSIGNED_BYTE,data);return t;
}
bool clip(const Rect& r){
    int l=std::max(0,(int)r.GetLeft()),t=std::max(0,(int)r.GetTop());
    int rr=std::min(W-1,(int)r.GetRight()),b=std::min(H-1,(int)r.GetBottom());
    if(rr<l||b<t)return false;
    glEnable(GL_SCISSOR_TEST);glScissor(l,H-1-b,rr-l+1,b-t+1);return true;
}
void quad(float x,float y,float w,float h,ColorType c,float opacity,float radius=0,int mode=0,GLuint tex=0,bool flip=false){
    if(w<=0||h<=0)return;
    float l=2*x/W-1,r=2*(x+w)/W-1,t=1-2*y/H,b=1-2*(y+h)/H;
    const GLfloat pos[]={l,t,l,b,r,t,r,b},uv[]={0,0,0,1,1,0,1,1};
    glUseProgram(program);glBindBuffer(GL_ARRAY_BUFFER,0);
    glVertexAttribPointer(aPos,2,GL_FLOAT,GL_FALSE,0,pos);glEnableVertexAttribArray(aPos);
    glVertexAttribPointer(aUV,2,GL_FLOAT,GL_FALSE,0,uv);glEnableVertexAttribArray(aUV);
    glUniform4f(uColor,c.red/255.f,c.green/255.f,c.blue/255.f,opacity*c.alpha/255.f);
    glUniform2f(uSize,w,h);glUniform1f(uRadius,std::max(0.f,std::min(radius,std::min(w,h)/2)));
    glUniform1i(uMode,mode);glUniform1i(uFlip,flip);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);glUniform1i(uTex,0);
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);
}
void rectQuad(const Rect&r,ColorType c,float alpha,float radius=0){
    quad(r.GetLeft(),r.GetTop(),r.GetWidth(),r.GetHeight(),c,alpha,radius);
}
class DoryGfx final: public BaseGfxEngine {
    bool valid(BufferInfo& dst){if(&dst!=&target){fail("non-GPU BufferInfo");return false;}return true;}
public:
    void Fill(BufferInfo& dst,const Rect& r,const ColorType color,const OpacityType opa) override {
        if(!valid(dst))return;rectQuad(r,color,opa/255.f);
    }
    void DrawRect(BufferInfo& dst,const Rect&r,const Rect& dirty,const Style&s,OpacityType opa) override{
        if(!valid(dst))return;
        if(s.borderWidth_!=0||s.enableGradient_||s.enableRadialGradient_){fail("DrawRect border/gradient");return;}
        if(!clip(dirty))return;
        rectQuad(r,s.bgColor_,(opa/255.f)*(s.bgOpa_/255.f),s.borderRadius_);glDisable(GL_SCISSOR_TEST);
    }
    void DrawArc(BufferInfo& dst,ArcInfo& a,const Rect& mask,const Style&s,OpacityType opa,uint8_t cap) override {
        if(!valid(dst))return;
        if(a.imgSrc||a.startAngle!=0||a.endAngle!=360||s.lineWidth_<a.radius||cap!=0){fail("DrawArc partial/stroke/image");return;}
        if(!clip(mask))return;
        quad(a.center.x-a.radius,a.center.y-a.radius,2*a.radius,2*a.radius,s.lineColor_,(opa/255.f)*(s.lineOpa_/255.f),a.radius);
        glDisable(GL_SCISSOR_TEST);
    }
    void DrawLetter(BufferInfo& dst,const uint8_t* map,const Rect& font,const Rect& sub,const uint8_t weight,const ColorType& color,const OpacityType opa) override{
        // Deliberately limited: tightly packed A8 glyph, 1 texel per destination pixel.
        if(!valid(dst))return;
        if(!map||weight!=8||font.GetWidth()<=0||font.GetHeight()<=0){fail("DrawLetter non-A8");return;}
        if(!clip(sub))return;
        GLuint tex=texture(font.GetWidth(),font.GetHeight(),GL_ALPHA,map);
        quad(font.GetLeft(),font.GetTop(),font.GetWidth(),font.GetHeight(),color,opa/255.f,0,2,tex);
        glDisable(GL_SCISSOR_TEST);glDeleteTextures(1,&tex);
    }
    void DrawLetter(BufferInfo& dst,const Rect& sub,LetterDataInfo& d) override{
        if(d.fontStrokeWidth!=0){fail("DrawLetter stroke");return;}
        DrawLetter(dst,d.fontMap,d.fontRect,sub,d.fontWeight,d.color,d.opa);
    }
    void DrawLine(BufferInfo&,const Point&,const Point&,const Rect&,int16_t,ColorType,OpacityType) override{fail("DrawLine");}
    void DrawLetterPath(BufferInfo&,const Rect&,LetterPathDataInfo&,const TransformMap*,const TransformDataInfo*) override{fail("DrawLetterPath");}
    void DrawLetterPathWithClip(BufferInfo&,const Rect&,const Rect&,LetterPathDataInfo&,const TransformMap*,const TransformDataInfo*) override{fail("DrawLetterPathWithClip");}
    void DrawCubicBezier(BufferInfo&,const Point&,const Point&,const Point&,const Point&,const Rect&,int16_t,ColorType,OpacityType) override{fail("DrawCubicBezier");}
    void DrawTransform(BufferInfo&,const Rect&,const Point&,ColorType,OpacityType,const TransformMap&,const TransformDataInfo&) override{fail("DrawTransform");}
    void ClipCircle(const ImageInfo*,float,float,float) override{fail("ClipCircle image");}
    void ClipScreenShape(const ImageInfo*,float,float,float,float) override{fail("ClipScreenShape image");}
    void ClipRadius(const ImageInfo*,float) override{fail("ClipRadius image");}
    void Blit(BufferInfo&,const Point&,const BufferInfo&,const Rect&,const BlendOption&) override{fail("Blit generic BufferInfo");}
    void DrawPath(BufferInfo&,void*,const Paint&,const Rect&,const Rect&,const Style&) override{fail("DrawPath");}
    void FillPath(BufferInfo&,void*,const Paint&,const Rect&,const Rect&,const Style&) override{fail("FillPath");}
    void FlushPath(BufferInfo&,const Rect&,const ColorType,const OpacityType,int16_t) override{fail("FlushPath");}
    uint8_t* AllocBuffer(uint32_t,uint32_t) override{fail("AllocBuffer generic");return nullptr;}
    void FreeBuffer(uint8_t*,uint32_t) override{fail("FreeBuffer generic");}
    BufferInfo* GetFBBufferInfo() override{return &target;}
    uint16_t GetScreenWidth() override{return W;}
    uint16_t GetScreenHeight() override{return H;}
};
DoryGfx engine;
bool pixel(const char*name,int x,int y,int r,int g,int b,int tol=5){
    GLubyte p[4]={};glReadPixels(x,H-1-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
    bool ok=glok(name)&&std::abs((int)p[0]-r)<=tol&&std::abs((int)p[1]-g)<=tol&&std::abs((int)p[2]-b)<=tol;
    std::printf("%s=%s RGBA=%u,%u,%u,%u\n",name,ok?"PASS":"FAIL",p[0],p[1],p[2],p[3]);
    if(!ok)failed=true;return ok;
}
}
extern "C" int dory_backend_init(int width,int height){
    if(width!=280||height!=280){std::printf("SURFACE_SIZE_UNSUPPORTED=%dx%d\n",width,height);return 1;}
    W=width;H=height;target.rect=Rect(0,0,W-1,H-1);target.width=W;target.height=H;target.mode=ARGB8888;target.stride=W*4;
    if(oh_easing_selftest())return 1;
    const char*vs="attribute vec2 pos;attribute vec2 uv;varying vec2 v;void main(){v=uv;gl_Position=vec4(pos,0.,1.);}";
    const char*fs="precision mediump float;varying vec2 v;uniform vec4 color;uniform vec2 size;uniform float radius;uniform int mode;uniform int flip;uniform sampler2D tex;void main(){vec2 p=abs((v-0.5)*size)-(size*0.5-vec2(radius));if(radius>0.0&&length(max(p,vec2(0.0)))>radius)discard;vec2 q=vec2(v.x,flip==1?1.0-v.y:v.y);vec4 c=color;if(mode==1)c*=texture2D(tex,q);if(mode==2)c.a*=texture2D(tex,q).a;gl_FragColor=c;}";
    GLuint v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);if(!v||!f)return 1;
    program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);glDeleteShader(v);glDeleteShader(f);if(!ok){puts("PROGRAM_LINK=FAIL");return 1;}
    aPos=glGetAttribLocation(program,"pos");aUV=glGetAttribLocation(program,"uv");uColor=glGetUniformLocation(program,"color");uSize=glGetUniformLocation(program,"size");uRadius=glGetUniformLocation(program,"radius");uMode=glGetUniformLocation(program,"mode");uFlip=glGetUniformLocation(program,"flip");uTex=glGetUniformLocation(program,"tex");
    if(aPos<0||aUV<0||uColor<0||uSize<0||uRadius<0||uMode<0||uFlip<0||uTex<0)return 1;
    layerTex=texture(W,H,GL_RGBA,nullptr);glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,layerTex,0);
    GLenum st=glCheckFramebufferStatus(GL_FRAMEBUFFER);std::printf("GPU_FBO_STATUS=0x%x\n",st);if(st!=GL_FRAMEBUFFER_COMPLETE||!glok("FBO"))return 1;
    BaseGfxEngine::InitGfxEngine(&engine);if(BaseGfxEngine::GetInstance()!=&engine)return 1;
    puts("ARKUI_BASE_GFX_ENGINE=PASS");puts("GPU_FBO=PASS");return 0;
}
extern "C" int dory_backend_frame(int frame){
    BaseGfxEngine* e=BaseGfxEngine::GetInstance();
    Rect full(0,0,279,279);Style s;
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,W,H);glDisable(GL_SCISSOR_TEST);glDisable(GL_DITHER);
    glClearColor(16/255.f,24/255.f,32/255.f,1);glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    e->Fill(target,Rect(10,10,79,69),Color::Red(),255);
    ArcInfo arc{};arc.center={130,40};arc.radius=30;arc.startAngle=0;arc.endAngle=360;
    s.lineWidth_=30;s.lineColor_=Color::Lime();s.lineOpa_=255;
    e->DrawArc(target,arc,full,s,255,0);
    s.bgColor_=Color::Blue();s.bgOpa_=255;s.borderWidth_=0;s.borderRadius_=15;
    e->DrawRect(target,Rect(180,10,269,69),full,s,255);
    e->Fill(target,Rect(10,90,79,159),Color::Blue(),255);
    e->Fill(target,Rect(40,120,109,189),Color::Red(),128);
    s.bgColor_=Color::White();s.borderRadius_=0;
    e->DrawRect(target,Rect(130,90,200,159),Rect(150,110,179,139),s,255);
    // Synthetic alpha glyph H, 20x40 pixels; not the OH font rasterizer.
    uint8_t glyph[20*40];for(int y=0;y<40;y++)for(int x=0;x<20;x++)glyph[y*20+x]=(x<4||x>=16||(y>=18&&y<22))?255:0;
    e->DrawLetter(target,glyph,Rect(225,100,244,139),full,8,Color::Yellow(),255);
    // GPU-drawn animation bar driven by the real ArkUI easing module.
    e->Fill(target,Rect(10,220,269,249),Color::GetColorFromRGB(50,60,70),255);
    int x=10+(int)(oh_animation_offset(frame)*340);
    s.bgColor_=Color::Cyan();s.borderRadius_=10;
    e->DrawRect(target,Rect(x,220,x+60,249),full,s,255);
    if(frame==0){
        pixel("OH_FILL",30,30,255,0,0);pixel("OH_CIRCLE",130,40,0,255,0);pixel("OH_CIRCLE_OUTSIDE",101,11,16,24,32);
        pixel("OH_ROUNDED_RECT",220,40,0,0,255);pixel("OH_ROUNDED_CORNER",180,10,16,24,32);
        pixel("GPU_ALPHA_BLEND",50,130,128,0,127);pixel("OH_CLIP_INSIDE",160,120,255,255,255);pixel("OH_CLIP_OUTSIDE",140,120,16,24,32);
        pixel("OH_GLYPH_ALPHA",226,110,255,255,0);pixel("OH_GLYPH_TRANSPARENT",234,110,16,24,32);
    }
    // Present offscreen GPU layer to the window; no CPU framebuffer copy.
    glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,W,H);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    quad(0,0,W,H,Color::White(),1,0,1,layerTex,true);
    if(frame==0||frame==60||frame==119){
        pixel("GPU_LAYER_PRESENT",30,30,255,0,0);
        pixel("OH_ANIMATED_BAR",x+25,234,0,255,255);
    }
    glok("frame");return failed?1:0;
}
extern "C" void dory_backend_destroy(){
    BaseGfxEngine::InitGfxEngine(nullptr);glBindFramebuffer(GL_FRAMEBUFFER,0);
    glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&layerTex);glDeleteProgram(program);
}
