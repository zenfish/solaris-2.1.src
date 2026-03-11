#include <sys/thread.h>
#include <sys/t_lock.h>

lockinfo
{*owner,<t}>O
<t,#(<o-<O)$<<lockinfo
{*next,<t}>t
,#(#(<t))$<ownedlocks.list.nxt
