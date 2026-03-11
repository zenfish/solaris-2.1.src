#include	<sys/types.h>
#include	<sys/thread.h>
#include	<sys/lwp.h>

_klwp
./n"oldcontext"16t"syscall"16t"ap"n{lwp_oldcontext,X}{lwp_syscall,X}{lwp_ap,X}
+/n"error"8t"eosys"8t"errcnt"n{lwp_error,B}{lwp_eosys,B}{lwp_errcnt,x}n"arg(s)"
+/{lwp_arg,8X}
+/n"ar0"16t"qsav.pc"16t"qsav.sp"n{lwp_ar0,X}{lwp_qsav,2X}
+/n"cursig"8t"curflt"8t"sysabrt"8t"asleep"8tn{lwp_cursig,B}{lwp_curflt,B}{lwp_sysabort,B}{lwp_asleep,B}n"sigaltstack"
+$<<sigaltstack{OFFSETOK}
+/n"curinfo"n{lwp_curinfo,X}n"siginfo"
+$<<ksiginfo{OFFSETOK}
+/n"sigoldmask"n{lwp_sigoldmask,2X}
+/n"pr_base"16t"pr_size"16t"pr_off"16t"pr_scale"n{lwp_prof.pr_base,X}{lwp_prof.pr_size,X}{lwp_prof.pr_off,X}{lwp_prof.pr_scale,X}
+/n"mstate"n{lwp_mstate,28X}
+/n"ru"n{lwp_ru,12X}
+/n"lastfault"16t"lastfaddr"n{lwp_lastfault,D}{lwp_lastfaddr,X}n"timer"
+$<<itimerval{OFFSETOK}
+$<<itimerval{OFFSETOK}
+$<<itimerval{OFFSETOK}
+/"oweupc"8t"ast"8t"state"8t"nostop"8t"cv"16t"lbolt"n{lwp_oweupc,B}{lwp_ast,B}{lwp_state,B}{lwp_nostop,B}{lwp_cv,x}16t{lwp_lbolt,X}
+/"utime"16t"stime"16t"thread"16t"procp"n{lwp_utime,X}{lwp_stime,X}{lwp_thread,X}{lwp_procp,X}{END}
