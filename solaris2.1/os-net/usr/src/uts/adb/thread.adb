#include <sys/thread.h>

_kthread
.
./n"link"16t"stk"16t"stksize"16t"affinity"n{t_link,X}{t_stk,X}{t_stksize,X}{t_affinity,X}
+/n"affinitycnt"16t"flag"16t"schedflag"16t"state"n{t_affinitycnt,X}{t_flag,X}{t_schedflag,X}{t_state,X}
+/"pri"16t"epri"16t"pc"16t"sp"n{t_pri,d}16t{t_epri,d}16t{t_pcb.val[0],X}{t_pcb.val[1],X}
+/"wchan0"16t"wchan"16t"cid"16t"clfuncs"n{t_wchan0,X}{t_wchan,X}{t_cid,X}{t_clfuncs,X}
+/n"cldata"16t"ctx"16t"lofault"16t"onfault"n{t_cldata,X}{t_ctx,X}{t_lofault,X}{t_onfault,X}
+/n"nofault"16t"swap"16t"lock"8t"dspskip"8t"cpu"n{t_nofault,X}{t_swap,X}{t_lock,B}{t_dispskip,B}{t_cpu,X}
+/n"intr"16t"delay_cv"16t"tid"16t"alarmid"n{t_intr,X}{t_delay_cv,x}16t{t_tid,D}{t_alarmid,X}"realitimer"
+$<<itimerval{OFFSETOK}
+/n"itimerid"16t"sigqueue"16t"sig"n{t_itimerid,X}{t_sigqueue,X}{t_sig,2X}
+/n"hold"16t""16t"forw"16t"back"n{t_hold,2X}{t_forw,X}{t_back,X}
+/n"lwp"16t"procp"16t"next"16t"prev"n{t_lwp,X}{t_procp,X}{t_next,X}{t_prev,X}
+/n"dntswap"8t"preempt"8t"trace"16t"whystop"8t"whatstop"n{t_dontswap,d}{t_preempt,d}{t_trace,X}{t_whystop,d}{t_whatstop,d}
+/n"sysnum"8t"pollflg"8t"sigpend"16t"cred"n{t_sysnum,d}{t_pollflag,B}{t_sigpending,B}16t{t_cred,X}
+/n"mstate"16t"waitrq"16t16t"rprof"n{t_mstate,D}{t_waitrq,2X}{t_rprof,X}
+/n"prioinv"16t"tstile_id"16t"sobj_type"16t"qnum"n{t_prioinv,X}{t_tstile_id,X}{t_sobj_type,B}16t{t_qnum,B}{END}
