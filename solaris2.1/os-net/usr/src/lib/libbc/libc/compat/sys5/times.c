#include <sys/types.h>
#include <sys/time.h>
#include <sys/times.h>

clock_t
times(tmsp)
	register struct tms *tmsp;
{
	return(_times(tmsp));
}
