/*
 * @(#)mputil.c - Rev 1.8 - 8/26/92
 */
static char sccsid[] = "@(#)mputil.c - Rev 1.8 - 8/26/92";

#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include "mptest_msg.h"
#include "mptest.h"
#include "sdrtns.h"
#ifdef SVR4
#include <sys/uadmin.h>
#endif
#include "../../../lib/include/libonline.h" /* sundiag standard include file */

#ifndef MIOCSPAM
#define MIOCSPAM _IOWR(M, 2, unsigned int) /* set processor affinity mask */
#define MIOCGPAM _IOWR(M, 3, unsigned int) /* set processor affinity mask */
#endif

extern int errno ;
extern char *sys_errlist[] ;

caddr_t v2p();	/* forward declaration */
unsigned getnextbitmsk();

int	pid ;
char 	*valloc();

int memfd = NULL;

/*
 *      get_cpumask() will return the processor mask in the
 *      system. If for a non-MP system, it return 1.
 *      (at least one bit should be set)
 */
unsigned
get_grandmask()
{
    unsigned mask ;

    mask = get_processors_mask();
    
    return(mask);
}
 
lock2cpu(mask)
unsigned *mask;
{

#ifdef SVR4

    int val, cpunum;

    cpunum = cpumask_to_cpunum(*mask);

    /* does not guarantee that this will work in SVR4 multiprocessor kernel */
    val = uadmin(A_ASSIGN_CPU, cpunum, AC_SET);

    if (val == -1)
	send_message(-UADMIN_ERR, ERROR, uadmin_err, errno, sys_errlist[errno]);
#else
    ioctl(memfd, MIOCSPAM, mask);
#endif SVR4
}

getcpu(mask)
unsigned *mask ;
{
#ifdef SVR4
#else
    ioctl(memfd, MIOCGPAM, mask);
#endif SVR4
}

count_ones(mask)
unsigned mask ;
{
    int cnt = 0;

    while ( mask ) 
    {
        if ( mask % 2 ) cnt++ ;
        mask /= 2 ;
    }
    return(cnt);
}

/*
 *  getnextbitmsk(base,mask), takes two bit mask. 'Mask' has
 *  one bit set, the same bit is also set in 'base'. 
 *  getnextbitmsk() will search the next higher bit that is
 *  set in base and return the mask with the found bit set.
 *  If mask is zero, getnextbitmsk() return the first
 *  lowest bit that is set(first call)
 *	
 *  Example : base = 19(1011 binary)
 *	      getnextbitmsk(base,0)	returns		1
 *	      getnextbitmsk(base,1) 	returns		2
 *	      getnextbitmsk(base,2) 	returns		16
 *	      getnextbitmsk(base,16) 	returns		1
 *	      getnextbitmsk(base,1) 	returns		2
 *	      getnextbitmsk(base,2) 	returns		16
 *			...
 */

unsigned
getnextbitmsk(base, mask)
unsigned base, mask;
{
    unsigned i, x ;

    if ( mask && !(base & mask)) /* ERROR */
    {
        send_message(-GETNEXTBITMSK_ERR, ERROR, getnextbitmsk_err);
    }
    do
    {
        if ( mask == 0 || mask > base ) mask = 1 ;
        else mask <<= 1 ;
    }
    while ( !(base & mask) ) ;
    return(mask);
}

/*
 *  rotate(base, current_number) returns a number increment by one
 *  and negates that number if it's an odd number.  This function
 *  rotates the number depending on the base value.
 *      Example:  rotate(5, 0) = -1
 *                rotate(5, 1) = 2
 *                rotate(5, 2) = -3
 *                rotate(5, 3) = 4
 *                rotate(5, 4) = 0
 */
rotate(base, current_number)
int base, current_number;
{
    if ( abs(current_number) < base - 1 )
    {
        if ( current_number >= 0 ) 
        {
            current_number++; 
	    return(-current_number);
	} 
        else 
	{ 
 	    current_number = -current_number; 
	    current_number++; 
            return(current_number); 
        }
    }
    else return(0);
}


/*
 *  cpumask_to_cpunum(cpu_mask) returns a cpu number corresponds to
 *  the bit position counting from the rightmost.
 *      Example:  cpumask_to_cpunum(1) = 0
 *                cpumask_to_cpunum(2) = 1
 *                cpumask_to_cpunum(4) = 2
 *                cpumask_to_cpunum(8) = 3
 */
int
cpumask_to_cpunum(cpu_mask)
unsigned cpu_mask;
{
    int i;
    unsigned mask_value;
 
    i = 0;
    mask_value = cpu_mask;
    if (mask_value == 1)
        return(0);
    else
    {   
        while(mask_value > 1)
        {
            mask_value >>= 1;
            i++;
        }
        return(i);
    }
}

int
processors(mask)
unsigned mask;
{
    int i = 0;
 
    while (mask > 0)
    {
        mask >>= 1;
        i++;
    }
    return(i);
}
