#include <sys/param.h>
#include <sys/types.h>
#include <sys/proc.h>

proc
.>D;<D/n"lbolt"16t"cid"16t"exec"16t"as"n{p_lbolt,X}{p_cid,X}{p_exec,X}{p_as,X}
+/n"uid"8t"sysid"8t"epid"n{p_uid,u}{p_sysid,u}{p_epid,D}n"lock"
+$<<mutex{OFFSETOK}
+/"crlock"
.$<<mutex{OFFSETOK}
+/n"cred"16t"swapcnt"16t"stat"8t"wcode"16t"wdata"n{p_cred,X}{p_swapcnt,D}{p_stat,B}{p_wcode,B}{p_wdata,X}
+/n"ppid"16t"link"16t"parent"n{p_ppid,U}{p_link,X}{p_parent,X}
+/n"child"16t"sibling"16t"next"16t"nextofkin"n{p_child,X}{p_sibling,X}{p_next,X}{p_nextofkin,X}
+/n"orphan"16t"nextorph"16t"pglink"16t"sessp"n{p_orphan,X}{p_nextorph,X}{p_pglink,X}{p_sessp,X}
+/n"pipd"16t"pgidp"n{p_pidp,X}{p_pgidp,X}
+/n"cpu"8t"brkflg"8t"brkflg_cv"16t"cv"8t"flg_cv"n{p_cpu,B}{p_brkflag,B}{p_brkflag_cv,x}16t{p_cv,x}{p_flag_cv,x}
+/"lwpexit"16t"holdlwps"16t"flag"16t"utime"n{p_lwpexit,x}16t{p_holdlwps,x}16t{p_flag,X}{p_utime,X}
+/n"stime"16t"cutime"16t"cstime"16t"segacct"n{p_stime,X}{p_cutime,X}{p_cstime,X}{p_segacct,X}
+/n"brkbase"16t"brksize"16t"sig"n{p_brkbase,X}{p_brksize,X}{p_sig,2X}
+/n"ignore"16t""16t"siginfo"n{p_ignore,2X}{p_siginfo,2X}
+/n"sigqueue"16t"lwptotal"16t"lwpcnt"16t"lwprcnt"n{p_sigqueue,X}{p_lwptotal,D}{p_lwpcnt,D}{p_lwprcnt,D}
+/nt"lwpblocked"16t"zombcnt"16t"zomblist"16t"tlist"n{p_lwpblocked,D}{p_zombcnt,D}{p_zomblist,X}{p_tlist,X}
+/n"sigmask"16t""16t"fltmask"16t"trace"n{p_sigmask,2X}{p_fltmask,X}{p_trace,X}
+/n"plist"16t"rlink"n{p_plist,X}16t{p_rlink,X}
+/n"srwchan_cv"16t"pri"16t"stksize"16t"user"n{p_srwchan_cv,x}16t{p_pri,U}{p_stksize,X}{p_user,X}
