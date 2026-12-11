#ifndef DORY_SAMGR_LOG_H
#define DORY_SAMGR_LOG_H
#include <stdio.h>
#define HILOG_MODULE_SAMGR 0
#define HILOG_INFO(module, ...) do { fprintf(stderr,"SAMGR INFO: "); fprintf(stderr,__VA_ARGS__); fputc('\n',stderr); } while(0)
#define HILOG_ERROR(module, ...) do { fprintf(stderr,"SAMGR ERROR: "); fprintf(stderr,__VA_ARGS__); fputc('\n',stderr); } while(0)
#endif
