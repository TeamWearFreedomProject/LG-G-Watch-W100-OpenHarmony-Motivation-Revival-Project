from pathlib import Path
s=Path("probe.c").read_text()
old='int main(void){setvbuf(stdout,NULL,_IONBF,0);puts("DORY-STAGE20A-GPU-BOOTSTRAP");'
assert s.count(old)==1
s=s.replace(old,'extern int dory_backend_init(int,int); extern int dory_backend_frame(int); extern void dory_backend_destroy(void);\nint main(void){setvbuf(stdout,NULL,_IONBF,0);puts("DORY-STAGE20D-ARKUI-GPU-BACKEND");')
s=s.replace('Dory GPU Stage 20A','Dory Stage 20D')
start=s.index('GLuint vs=shader(GL_VERTEX_SHADER,')
end=s.index('printf("EGL_SWAP_COUNT=%d\\n",frames);',start)
s=s[:start]+'''EGLint width=0,height=0;EGL_CHECK(eglQuerySurface(ed,es,EGL_WIDTH,&width));EGL_CHECK(eglQuerySurface(ed,es,EGL_HEIGHT,&height));
printf("SURFACE_SIZE=%dx%d\\n",width,height);
if(!adreno||dory_backend_init(width,height))return 1;
int frames=0;
for(int i=0;i<120&&!closed;i++){
    if(wl_display_dispatch_pending(d)<0)return 1;
    if(dory_backend_frame(i))return 1;
    EGL_CHECK(eglSwapBuffers(ed,es));frames++;
    if(i%30==0)printf("SWAP_COUNT=%d\\n",frames);
    usleep(33000);
}
dory_backend_destroy();
'''+s[end:]
s=s.replace('puts("STAGE20A_DONE");return adreno&&frames==120?0:3;','if(adreno&&frames==120){puts("STAGE20D_PASS");return 0;}puts("STAGE20D_FAIL");return 3;')
Path("stage20d/generated_probe.c").write_text(s)
