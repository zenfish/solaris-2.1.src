#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>

clock_t
times(tmsp)
	register struct tms *tmsp;
{
	int ret;

	ret = _times(tmsp);

	if (ret == -1)
		return(ret);
	else
		return(0);
}
