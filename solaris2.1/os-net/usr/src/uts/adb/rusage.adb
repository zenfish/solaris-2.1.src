#include <sys/types.h>
#include <sys/time.h>
#include <sys/rusage.h>

rusage
./"utime.sec"16t"utime.usec"16t"stime.sec"16t"stime.usec"n{ru_utime,2X}{ru_stime,2X}
+/"maxrss"16t"ixrss"16t"idrss"16t"isrss"n{ru_maxrss,U}{ru_ixrss,U}{ru_idrss,U}{ru_isrss,U}
+/"minflt"16t"majflt"16t"nswap"16t"inblock"n{ru_minflt,U}{ru_majflt,U}{ru_nswap,U}{ru_inblock,U}
+/"oublock"16t"msgsnd"16t"msgrcv"16t"nsignals"n{ru_oublock,U}{ru_msgsnd,U}{ru_msgrcv,U}{ru_nsignals,U}
+/"nvcsw"16t"nivcsw"n{ru_nvcsw,U}{ru_nivcsw,U}{END}
