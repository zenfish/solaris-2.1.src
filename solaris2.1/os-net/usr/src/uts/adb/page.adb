#include <sys/types.h>
#include <sys/t_lock.h>
#include <vm/page.h>

page
./"flags"8t"nrm"8t"cv"8t"mapping         selock"nB{OFFSETOK}{p_nrm,B}{p_cv,x}{p_mapping,X}{p_selock,X}
+/"vnode"16t"offset"16t"hash"16t"vpnext"n{p_vnode,X}{p_offset,X}{p_hash,X}{p_vpnext,X}
+/"vpprev"16t"iolock.type"16t"iolock.waiters"n{p_vpprev,X}{p_iolock.type,B}16t{p_iolock.waiters,d}
+/"iolock.count"16t"next"16t"prev"n{p_iolock.count,D}{p_next,X}{p_prev,X}
+/"lckcnt"8t"cowcnt"8t"pagenum"n{p_lckcnt,x}{p_cowcnt,x}{p_pagenum,X}{END}
