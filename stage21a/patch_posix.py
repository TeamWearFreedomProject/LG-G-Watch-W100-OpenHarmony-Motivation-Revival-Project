from pathlib import Path
p=Path("upstream/samgr/samgr/adapter/posix/thread_adapter.c")
s=p.read_text()
start=s.index("#ifdef SAMGR_LINUX_ADAPTER")
end=s.index("    (void) pthread_once",start)
assert "pthread_attr_setschedpolicy(&threadAttr, SCHED_RR);" in s[start:end]
s=s[:start]+"""    /* Dory: normal scheduling works without CAP_SYS_NICE. */
    struct sched_param sched = {0};
    pthread_attr_setinheritsched(&threadAttr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&threadAttr, SCHED_OTHER);
    pthread_attr_setschedparam(&threadAttr, &sched);
"""+s[end:]
old="    int errno = pthread_create(&threadId, &threadAttr, run, argv);"
assert s.count(old)==1
s=s.replace(old,old+"\n    pthread_attr_destroy(&threadAttr);")
p.write_text(s)
