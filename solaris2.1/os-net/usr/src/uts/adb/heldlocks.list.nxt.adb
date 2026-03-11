#include <sys/thread.h>
#include <sys/t_lock.h>

lockinfo
<t,#(#{*owner,<t})$<<lockinfo
{*next,<t}>t
,#(#(<t))$<heldlocks.list.nxt
