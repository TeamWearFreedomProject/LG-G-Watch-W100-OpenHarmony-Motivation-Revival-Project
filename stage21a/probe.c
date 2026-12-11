#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdatomic.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/resource.h>
#include <gnu/libc-version.h>
#include "samgr_lite.h"
#include "ohos_errno.h"

enum { MSG_CLOCK=100, MSG_STATUS=101, MSG_TICK=102 };
static Identity clockId,statusId,tickId;
static atomic_int clockReady,statusReady,tickReady,bootMask,received,ack,errors;
static pthread_t caller;
static int64_t resultTime;
static int resultUid;
static const char *boot_name(Service *s){(void)s;return BOOTSTRAP_SERVICE;}
static const char *clock_name(Service *s){(void)s;return "DoryClock";}
static const char *status_name(Service *s){(void)s;return "DoryStatus";}
static TaskConfig config(Service *s){(void)s;return (TaskConfig){LEVEL_MIDDLE,PRI_NORMAL,32768,32,SHARED_TASK};}
static BOOL boot_init(Service *s,Identity id){(void)s;return id.queueId!=NULL;}
static BOOL boot_message(Service *s,Request *r){
    (void)s;
    if(r->msgId==BOOT_SYS_COMPLETED||r->msgId==BOOT_APP_COMPLETED){
        printf("BOOT_MESSAGE=%d\n",r->msgId);
        atomic_fetch_or(&bootMask,1<<r->msgId);
    }
    return TRUE; // upstream worker sends default response, advances bootstrap
}
static BOOL clock_init(Service *s,Identity id){(void)s;clockId=id;atomic_store(&clockReady,1);return id.queueId!=NULL;}
static BOOL status_init(Service *s,Identity id){(void)s;statusId=id;atomic_store(&statusReady,1);return id.queueId!=NULL;}
static BOOL clock_message(Service *s,Request *r){
    (void)s;
    if(r->msgId!=MSG_CLOCK||r->msgValue!=0x21a001||pthread_equal(pthread_self(),caller)){atomic_fetch_add(&errors,1);return FALSE;}
    resultTime=(int64_t)time(NULL);
    atomic_fetch_or(&received,1);return TRUE;
}
static BOOL status_message(Service *s,Request *r){
    (void)s;
    if(r->msgId!=MSG_STATUS||r->msgValue!=0x21a002||pthread_equal(pthread_self(),caller)){atomic_fetch_add(&errors,1);return FALSE;}
    resultUid=(int)getuid();atomic_fetch_or(&received,2);return TRUE;
}
static const char *tick_name(Feature *f){(void)f;return "Tick";}
static void tick_init(Feature *f,Service *s,Identity id){(void)f;(void)s;tickId=id;atomic_store(&tickReady,1);}
static void tick_stop(Feature *f,Identity id){(void)f;(void)id;}
static BOOL tick_message(Feature *f,Request *r){
    (void)f;
    if(r->msgId!=MSG_TICK||r->msgValue!=0x21a003||pthread_equal(pthread_self(),caller)){atomic_fetch_add(&errors,1);return FALSE;}
    atomic_fetch_or(&received,4);return TRUE;
}
static Service bootstrap={boot_name,boot_init,boot_message,config};
static Service clockSvc={clock_name,clock_init,clock_message,config};
static Service statusSvc={status_name,status_init,status_message,config};
static Feature tick={tick_name,tick_init,tick_stop,tick_message};
static IUnknownEntry clockApi={.ver=DEFAULT_VERSION,.ref=1,.iUnknown={DEFAULT_IUNKNOWN_IMPL}};
static IUnknownEntry statusApi={.ver=DEFAULT_VERSION,.ref=1,.iUnknown={DEFAULT_IUNKNOWN_IMPL}};
static IUnknownEntry tickApi={.ver=DEFAULT_VERSION,.ref=1,.iUnknown={DEFAULT_IUNKNOWN_IMPL}};
static void response(const Request *r,const Response *resp){
    if(!resp||resp->len!=0||pthread_equal(pthread_self(),caller)){atomic_fetch_add(&errors,1);return;}
    if(r->msgId==MSG_CLOCK&&r->msgValue==0x21a001)atomic_fetch_or(&ack,1);
    else if(r->msgId==MSG_STATUS&&r->msgValue==0x21a002)atomic_fetch_or(&ack,2);
    else if(r->msgId==MSG_TICK&&r->msgValue==0x21a003)atomic_fetch_or(&ack,4);
    else atomic_fetch_add(&errors,1);
}
static void check(const char *name,int ok){printf("%s=%s\n",name,ok?"PASS":"FAIL");if(!ok){puts("STAGE21A_FAIL");exit(1);}}
static int lookup(IUnknown *p,IUnknown *expected){
    if(p!=expected)return 0;
    void *out=NULL;
    if(p->QueryInterface(p,DEFAULT_VERSION,&out)!=EC_SUCCESS||out!=p)return 0;
    return p->Release(p)==1;
}
static void delay(void){struct timespec ts={0,10000000};nanosleep(&ts,NULL);}
static void *thread_probe(void *arg){return arg;}
static void preflight(void){
    struct rlimit lim;
    if(getrlimit(RLIMIT_NPROC,&lim)==0)printf("RLIMIT_NPROC=%llu\n",(unsigned long long)lim.rlim_cur);
    if(getrlimit(RLIMIT_STACK,&lim)==0)printf("RLIMIT_STACK=%llu\n",(unsigned long long)lim.rlim_cur);
    printf("GLIBC=%s\nCALLER_SCHED_POLICY=%d\n",gnu_get_libc_version(),sched_getscheduler(0));
    pthread_t t;void *out=NULL;static int marker=21;
    int rc=pthread_create(&t,NULL,thread_probe,&marker);
    printf("PTHREAD_PREFLIGHT_CREATE=%d (%s)\n",rc,strerror(rc));
    if(rc!=0){check("PTHREAD_PREFLIGHT",0);}
    rc=pthread_join(t,&out);printf("PTHREAD_PREFLIGHT_JOIN=%d (%s)\n",rc,strerror(rc));
    check("PTHREAD_PREFLIGHT",rc==0&&out==&marker);
}
int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    puts("DORY-STAGE21A-SAMGR-LITE");
    puts("UPSTREAM_COMPONENT=systemabilitymgr_samgr_lite");
    puts("UPSTREAM_COMMIT=c3e127e66d37b4b2f92a3cbd217d87aea508a502");
    puts("THREAD_POLICY=INHERIT");
    puts("BUILD_REVISION=21A-FIX1");
    puts("REGISTRY_SCOPE=IN_PROCESS");
    struct utsname u;if(uname(&u)==0)printf("KERNEL=%s\nARCH=%s\n",u.release,u.machine);
    printf("UID=%d\n",(int)getuid());
    preflight();
    caller=pthread_self();
    SamgrLite *m=SAMGR_GetInstance();check("SAMGR_INSTANCE",m!=NULL);
    check("BOOTSTRAP_REGISTER",m->RegisterService(&bootstrap));
    check("CLOCK_REGISTER",m->RegisterService(&clockSvc));
    check("STATUS_REGISTER",m->RegisterService(&statusSvc));
    check("DUPLICATE_REJECTED",!m->RegisterService(&clockSvc));
    check("FEATURE_REGISTER",m->RegisterFeature("DoryClock",&tick));
    check("CLOCK_API_REGISTER",m->RegisterDefaultFeatureApi("DoryClock",GET_IUNKNOWN(clockApi)));
    check("STATUS_API_REGISTER",m->RegisterDefaultFeatureApi("DoryStatus",GET_IUNKNOWN(statusApi)));
    check("FEATURE_API_REGISTER",m->RegisterFeatureApi("DoryClock","Tick",GET_IUNKNOWN(tickApi)));
    check("MISSING_API_REJECTED",m->GetDefaultFeatureApi("Missing")==NULL);
    check("CLOCK_API_LOOKUP",lookup(m->GetDefaultFeatureApi("DoryClock"),GET_IUNKNOWN(clockApi)));
    check("STATUS_API_LOOKUP",lookup(m->GetDefaultFeatureApi("DoryStatus"),GET_IUNKNOWN(statusApi)));
    check("FEATURE_API_LOOKUP",lookup(m->GetFeatureApi("DoryClock","Tick"),GET_IUNKNOWN(tickApi)));
    SAMGR_Bootstrap();
    for(int i=0;i<500&&(!atomic_load(&clockReady)||!atomic_load(&statusReady)||!atomic_load(&tickReady)||atomic_load(&bootMask)!=3);i++)delay();
    check("BOOTSTRAP_PHASES",atomic_load(&bootMask)==3);
    check("SERVICE_INITIALIZE",atomic_load(&clockReady)&&atomic_load(&statusReady)&&clockId.queueId&&statusId.queueId&&clockId.serviceId!=statusId.serviceId);
    check("FEATURE_INITIALIZE",atomic_load(&tickReady)&&tickId.queueId&&tickId.serviceId==clockId.serviceId&&tickId.featureId>=0);
    printf("SERVICE_IDS=%d,%d FEATURE_ID=%d\n",clockId.serviceId,statusId.serviceId,tickId.featureId);
    Request a={.msgId=MSG_CLOCK,.msgValue=0x21a001},b={.msgId=MSG_STATUS,.msgValue=0x21a002},c={.msgId=MSG_TICK,.msgValue=0x21a003};
    check("CLOCK_REQUEST",SAMGR_SendRequest(&clockId,&a,response)==EC_SUCCESS);
    check("STATUS_REQUEST",SAMGR_SendRequest(&statusId,&b,response)==EC_SUCCESS);
    check("FEATURE_REQUEST",SAMGR_SendRequest(&tickId,&c,response)==EC_SUCCESS);
    for(int i=0;i<500&&atomic_load(&ack)!=7;i++)delay();
    check("WORKER_DISPATCH",atomic_load(&received)==7&&atomic_load(&errors)==0);
    check("RESPONSE_CALLBACKS",atomic_load(&ack)==7&&atomic_load(&errors)==0);
    printf("CLOCK_EPOCH=%lld\nSTATUS_UID=%d\n",(long long)resultTime,resultUid);
    check("CLOCK_VALUE",resultTime>0);
    check("STATUS_VALUE",resultUid==(int)getuid());
    puts("STAGE21A_PASS");
    // Isolated test process owns its threads. No racy removal of live services.
    return 0;
}
