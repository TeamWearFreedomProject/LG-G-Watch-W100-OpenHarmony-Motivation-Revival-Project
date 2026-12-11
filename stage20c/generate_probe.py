#!/usr/bin/env python3
from pathlib import Path
s = Path("probe.c").read_text()
def change(old, new):
    global s
    if s.count(old) != 1:
        raise RuntimeError("Stage 20A source changed: " + old[:100])
    s = s.replace(old, new, 1)
change('int main(void){setvbuf(stdout,NULL,_IONBF,0);puts("DORY-STAGE20A-GPU-BOOTSTRAP");',
       'extern int oh_easing_selftest(void); extern float oh_animation_offset(int frame);\nint main(void){setvbuf(stdout,NULL,_IONBF,0);puts("DORY-STAGE20C-ARKUI-ANIMATION");if(oh_easing_selftest()!=0)return 1;')
change('attribute vec2 p; void main(){gl_Position=vec4(p,0.,1.);}',
       'attribute vec2 p; uniform float offsetX; void main(){gl_Position=vec4(p.x+offsetX,p.y,0.,1.);}')
change('glUseProgram(p);const GLfloat verts[]={-0.7f,-0.7f,0.7f,-0.7f,0.0f,0.7f};',
       'glUseProgram(p);GLint offsetLoc=glGetUniformLocation(p,"offsetX");if(offsetLoc<0)return 1;const GLfloat verts[]={-0.3f,-0.3f,0.3f,-0.3f,0.0f,0.3f};')
change('glClearColor(0.,0.,(i%60)/100.f+0.25f,1.);',
       'float offset=oh_animation_offset(i);glUniform1f(offsetLoc,offset);glClearColor(0.,0.,0.25f+offset,1.);')
change('if(i==0){unsigned char px[4]={0};glReadPixels(width/2,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);',
       'if(i%30==0||i==119){unsigned char px[4]={0};int x=(int)((1.f+offset)*width/2);glReadPixels(x,height/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);printf("OH_GPU_FRAME=%d OFFSET=%f\\n",i,offset);')
change('Dory GPU Stage 20A','Dory ArkUI Stage 20C') if s.count('Dory GPU Stage 20A')==1 else None
s=s.replace('Dory GPU Stage 20A','Dory ArkUI Stage 20C')
change('puts("STAGE20A_DONE");return adreno&&frames==120?0:3;',
       'if(adreno&&frames==120){puts("STAGE20C_PASS");return 0;}puts("STAGE20C_FAIL");return 3;')
Path("stage20c/generated_probe.c").write_text(s)
