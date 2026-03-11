#include <sys/param.h>
#include <sys/types.h>
#include <sys/proc.h>

#ifdef this_is_a_comment_to_adbgen
#/*
# * Beware, the sizeof construct gives the structure size,
# * which may include padding for alignment constraints.
# * In the case below, the proc contains a double so it is
# * aligned in size to a double word boundary.  When calculating
# * the address of the uarea (included in the proc structure) if
# * you subtract the sizeof the user struct you end up being
# * off by one word, thus the -4.
# */
#endif

proc
.>p
$<<u.sizeof
<p+{SIZEOF}-4-<U$<u
