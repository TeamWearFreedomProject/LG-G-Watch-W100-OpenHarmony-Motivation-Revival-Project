#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include "utils_file.h"
#define CHECK(name,expr) do{if(!(expr)){printf("%s=FAIL\n",name);goto cleanup;}printf("%s=PASS\n",name);}while(0)
int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    puts("DORY-STAGE20B-OPENHARMONY-NATIVE");
    struct utsname u;if(uname(&u)==0)printf("KERNEL=%s\nARCH=%s\n",u.release,u.machine);
    printf("UID=%ld\n",(long)getuid());
    puts("UPSTREAM_COMPONENT=commonlibrary_utils_lite");
    puts("UPSTREAM_COMMIT=1e88eb4db9ccf57ad51c371dba6710842c99c25d");
    char dir[]="/tmp/dory-oh-20b-XXXXXX";if(!mkdtemp(dir)){perror("mkdtemp");return 1;}
    char a[128],b[128],c[128],data[513],buf[513];snprintf(a,sizeof(a),"%s/settings",dir);snprintf(b,sizeof(b),"%s/copy",dir);snprintf(c,sizeof(c),"%s/moved",dir);
    for(size_t i=0;i<sizeof(data);i++)data[i]=(char)(i%251);
    int fd=-1,rc=1;unsigned int size=0;
    CHECK("OH_FILE_OPEN",(fd=UtilsFileOpen(a,O_RDWR_FS|O_CREAT_FS|O_EXCL_FS,0))>=0);
    CHECK("OH_FILE_WRITE",UtilsFileWrite(fd,data,sizeof(data))==(int)sizeof(data));
    CHECK("OH_FILE_SEEK",UtilsFileSeek(fd,100,SEEK_SET_FS)==100);
    CHECK("OH_FILE_READ",UtilsFileRead(fd,buf,100)==100&&memcmp(buf,data+100,100)==0);
    CHECK("OH_FILE_CLOSE",UtilsFileClose(fd)==0);fd=-1;
    CHECK("OH_FILE_STAT",UtilsFileStat(a,&size)==0&&size==sizeof(data));
    CHECK("OH_FILE_COPY",UtilsFileCopy(a,b)==0);
    CHECK("OH_FILE_MOVE",UtilsFileMove(b,c)==0&&UtilsFileStat(b,&size)<0);
    CHECK("OH_FILE_REOPEN",(fd=UtilsFileOpen(c,O_RDONLY_FS,0))>=0);
    CHECK("OH_FILE_INTEGRITY",UtilsFileRead(fd,buf,sizeof(buf))==(int)sizeof(buf)&&memcmp(buf,data,sizeof(data))==0);
    CHECK("OH_FILE_CLOSE_AGAIN",UtilsFileClose(fd)==0);fd=-1;
    CHECK("OH_FILE_DELETE",UtilsFileDelete(a)==0&&UtilsFileDelete(c)==0);
    CHECK("OH_FILE_MISSING",UtilsFileOpen(a,O_RDONLY_FS,0)<0);
    rc=0;
cleanup:
    if(fd>=0)UtilsFileClose(fd);unlink(a);unlink(b);unlink(c);if(rmdir(dir)<0){perror("rmdir");rc=1;}
    puts(rc?"STAGE20B_FAIL":"STAGE20B_PASS");return rc;
}
