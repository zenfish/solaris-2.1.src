#include <sys/cpuvar.h>

cpu
./"id"8t"flags"8t"thread"16t"idle_t"16t"lwp"8t"callo"n{cpu_id,B}{cpu_flags,x}{cpu_thread,X}{cpu_idle_thread,X}{cpu_lwp,X}{cpu_callo,X}
+/"runrun"8t"kprnrn"8t"chsnlevel"8t"dispthread"n{cpu_runrun,B}{cpu_kprunrun,B}{cpu_chosen_level,d}{cpu_dispthread,X}
+/"intr_stack"16t"on_intr"16t"intr_thread"16t"intr_actv"n{cpu_intr_stack,X}{cpu_on_intr,X}{cpu_intr_thread,X}{cpu_intr_actv,X}
+/"base_spl"16t"caddr1"16t"caddr2"n{cpu_base_spl,D}{cpu_caddr1,X}{cpu_caddr2,X}{END}
