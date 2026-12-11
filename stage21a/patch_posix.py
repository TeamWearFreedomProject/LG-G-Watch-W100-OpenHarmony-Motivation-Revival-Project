from pathlib import Path
p=Path("upstream/samgr/samgr/adapter/posix/thread_adapter.c")
s=p.read_text()
s=s.replace("#include <unistd.h>","#include <unistd.h>\n#include <stdio.h>\n#include <string.h>")
start=s.index("    pthread_attr_t threadAttr;")
end=s.index("    MUTEX_GlobalLock();",start)
assert "pthread_attr_setschedpolicy(&threadAttr, SCHED_RR);" in s[start:end]
s=s[:start]+"""    /* Dory: inherit caller scheduling, avoid explicit sched_setscheduler on old kernels. */
    (void)pthread_once(&g_localKeyOnce, KeyCreate);
    pthread_t threadId = 0;
    pthread_attr_t threadAttr;
    int rc = pthread_attr_init(&threadAttr);
    if (rc != 0) {
        fprintf(stderr, "THREAD_ATTR_INIT=%d (%s)\\\\n", rc, strerror(rc));
        return NULL;
    }
    size_t stack = attr->stackSize;
    if (stack < 131072) stack = 131072;
    int stack_rc = pthread_attr_setstacksize(&threadAttr, stack);
    int inherit_rc = pthread_attr_setinheritsched(&threadAttr, PTHREAD_INHERIT_SCHED);
    fprintf(stderr, "THREAD_ATTR name=%s stack=%zu stack_rc=%d inherit_rc=%d\\\\n",
            attr->name, stack, stack_rc, inherit_rc);
    rc = pthread_create(&threadId, &threadAttr, run, argv);
    pthread_attr_destroy(&threadAttr);
    fprintf(stderr, "THREAD_CREATE name=%s rc=%d (%s)\\\\n", attr->name, rc, strerror(rc));
    if (rc != 0) {
        rc = pthread_create(&threadId, NULL, run, argv);
        fprintf(stderr, "THREAD_CREATE_DEFAULT rc=%d (%s)\\\\n", rc, strerror(rc));
    }
    if (rc != 0) return NULL;

"""+s[end:]
# Python triple quoted C strings above use escaped newline; normalize to C escape.
s=s.replace("\\\\n", "\\n")
p.write_text(s)
