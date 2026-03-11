#ifndef _KERNEL
#define _KERNEL
#endif
#include <sys/types.h>
#include <sys/file.h>

file
./"next"16t"prev"16t"flag"8t"count"n{f_next,X}{f_prev,X}{f_flag,x}{f_count,d}
+/"vnode"16t"offset"n{f_vnode,X}{f_offset,2X}
+/"cred"n{f_cred,X}{END}
