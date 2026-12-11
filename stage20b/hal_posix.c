/* Dory POSIX adapter for OpenHarmony utils_lite file HAL. */
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>
#include <errno.h>
#include <stdint.h>
#include "hal_file.h"
#include "utils_file.h"
int HalFileOpen(const char *path,int flags,int mode) {
    (void)mode;
    int f;
    switch(flags&3){case O_RDONLY_FS:f=O_RDONLY;break;case O_WRONLY_FS:f=O_WRONLY;break;case O_RDWR_FS:f=O_RDWR;break;default:errno=EINVAL;return -1;}
    if(flags&O_CREAT_FS)f|=O_CREAT;
    if(flags&O_EXCL_FS)f|=O_EXCL;
    if(flags&O_TRUNC_FS)f|=O_TRUNC;
    if(flags&O_APPEND_FS)f|=O_APPEND;
    return open(path,f|O_CLOEXEC,0600);
}
int HalFileClose(int fd){return close(fd);}
int HalFileRead(int fd,char *buf,unsigned int len){if(len>INT_MAX){errno=EINVAL;return -1;}ssize_t n;do{n=read(fd,buf,len);}while(n<0&&errno==EINTR);return (int)n;}
int HalFileWrite(int fd,const char *buf,unsigned int len){if(len>INT_MAX){errno=EINVAL;return -1;}unsigned int done=0;while(done<len){ssize_t n=write(fd,buf+done,len-done);if(n<0&&errno==EINTR)continue;if(n<=0)return done?(int)done:-1;done+=(unsigned int)n;}return (int)done;}
int HalFileDelete(const char *path){return unlink(path);}
int HalFileStat(const char *path,unsigned int *size){struct stat s;if(!size){errno=EINVAL;return -1;}if(stat(path,&s)<0)return -1;if(s.st_size<0||(uintmax_t)s.st_size>UINT_MAX){errno=EOVERFLOW;return -1;}*size=(unsigned int)s.st_size;return 0;}
int HalFileSeek(int fd,int offset,unsigned int whence){int w;switch(whence){case SEEK_SET_FS:w=SEEK_SET;break;case SEEK_CUR_FS:w=SEEK_CUR;break;case SEEK_END_FS:w=SEEK_END;break;default:errno=EINVAL;return -1;}off_t n=lseek(fd,offset,w);if(n<0)return -1;if(n>INT_MAX){errno=EOVERFLOW;return -1;}return (int)n;}
