#include <sys/proc.h>

pid
.>P
,#(<P)$<setproc.nop
{*pid_link,<P},#(#(<p-{*pid_id,<P}))$<setproc.nxt
*(*procdir+((*(<P)&0xffffff)*4))$<setproc.done
