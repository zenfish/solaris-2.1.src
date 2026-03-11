/*
 *static char     frefsccsid[] = "@(#)viking.c 1.2 8/19/92 Copyright Sun Microsystems";
 */

#include <math.h>
#include "sdrtns.h"

extern double debugdouble;

log_test_dp()
{
int i ; 
double x , y, z ;

x = 2.6334763075975378e-03;
y = log(x);

    for (i=1 ; i<1000000 ; i++) {
        z=log(x);
	if (z != y) { 
		send_message(0, ERROR, "\nlog-test failed: int = %d, expected / observed = %X / %X\n", i, y, z);
		return(-1); 
	} 
    }
    return(0);
}
