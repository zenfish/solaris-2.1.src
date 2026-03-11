#include <sys/param.h>
#include <sys/types.h>
#include <sys/ts.h>

tsproc
./"timeleft"16t"cpupri"8t"uprilim"8t"upri"8t"umdpri"8t"nice"n{ts_timeleft,D}{ts_cpupri,d}{ts_uprilim,d}{ts_upri,d}{ts_umdpri,d}{ts_nice,v}
+/"flags"8t"dispwt"8t"tp"16t"pstatp"16t"pprip"n{ts_flags,B}{ts_dispwait,d}{ts_tp,X}{ts_pstatp,X}{ts_pprip,X}
+/"pflagp"16t"next"16t"prev"n{ts_pflagp,X}{ts_next,X}{ts_prev,X}{END}
