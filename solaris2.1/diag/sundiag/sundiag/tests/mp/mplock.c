/*
 * @(#)mplock.c - Rev 1.12 - 8/26/92
 */
/************************************************************************/
/*									*/
/*   NAME:								*/
/*	MP lock/unlock test      					*/
/*									*/
/*   DESCRIPTION:							*/
/*	main process fork one child process for each processor and lock */
/*	its PAM to the processor. All process shared a common cachable 	*/
/*	page. Than all process tris to get the lock by using the SPARC	*/
/*	atomic instruction - ldstub.					*/
/*	All process shares a common page which hold the lock and the	*/
/*	trace buffer. Each						*/
/*									*/
/*		-----------------------					*/
/*		|   lock    	      | <------- mplock_vaddr	        */
/*		-----------------------					*/
/*		| trace write pointer | ---  <-- mplock_vaddr+4		*/
/*		-----------------------	   |				*/
/*		|		      |    | <-- mplock_vaddr+8		*/
/*		| trace buffer	      |    |				*/
/*		|		      |<--- 				*/
/*		|    ...	      |					*/
/*		-----------------------					*/
/*									*/
/************************************************************************/
static char sccsid[] = "@(#)mplock.c - Rev 1.12 - 8/26/92";
#include <stdio.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include "mptest.h"
#include "mptest_msg.h"
#include "sdrtns.h"
#define	TRCBUFSIZ 1000

extern unsigned mask ;
extern int number_processors;
extern int errno;
extern char *sys_errlist[];

char 	*valloc();
unsigned **traceptr;
int mplock_created;
static int mplock_fd, mplock_pagesize;
static unsigned *mplock_vaddr;

setup_mplock()
{

    func_name = "setup_mplock";
    TRACE_IN
 
    mplock_created = FALSE;
 
    mplock_pagesize = getpagesize();

    mplock_vaddr = (unsigned *)valloc(mplock_pagesize) ; /* parent create a page */

    if ((mplock_fd = open("/dev/zero",O_RDWR)) < 0) 
    {
        send_message(-OPEN_MEM_ERR, ERROR, open_mem_err);
    }
    else mplock_created = TRUE;

    if (mplock_created)
    {
        if ( (mmap((caddr_t)mplock_vaddr, mplock_pagesize, PROT_READ | PROT_WRITE ,
               MAP_FIXED | MAP_SHARED,
               mplock_fd,(off_t)0)) == (caddr_t)-1) {
            send_message(-MMAP_ERR, ERROR, mmap_err, "Lock/Unlock");
        }
        mlock((caddr_t)mplock_vaddr, mplock_pagesize);

        traceptr = (unsigned **)(mplock_vaddr + 1) ;
        *traceptr = mplock_vaddr + 2 ;
        *mplock_vaddr = 0 ;    /* initialize to not locked */
	mplock(mplock_vaddr);	/* parent get and hold the lock */
    } 

    TRACE_OUT

}

get_set_go()
{
	sleep(2);	/* and wait for children to come to start line */
	mpunlk(mplock_vaddr);	/* 1-2-3 go! */
}

lock_unlock(process_number,cpu_mask)
int process_number;
unsigned cpu_mask;
{
    int i, cpu;
    int wait_time;

    srand48(getpid());
    cpu = cpumask_to_cpunum(cpu_mask);
    send_message(0, VERBOSE, lock_unlock_start, process_number, cpu);

    /* All process come down to here, all free spinning */
    i = TRCBUFSIZ/(number_processors*5) ;
    while (i--)
    {
	mplock(mplock_vaddr);
	/*
	 * ONLY one processor/thread is allowed in this code section
	 */
	 **traceptr = cpu_mask ; /* 1 -> '1' */
#ifdef SVR4
	wait_time = (int)lrand48() % 5120 ;
	while(wait_time--);
#else
	 usleep(10000);
#endif SVR4
	 (*traceptr)++ ;
	 mpunlk(mplock_vaddr);
    }

    send_message(0, VERBOSE, lock_unlock_end, process_number, cpu);
    _exit(0);
}

print_trace_buffer(process_number, cpu_mask)
int process_number;
unsigned cpu_mask;
{
    int j, err, cpu;
    unsigned *pt, **tail ;
    int loop, status;
    char buffer[TRCBUFSIZ], tmp_buffer[30];

    cpu = cpumask_to_cpunum(cpu_mask);

    pt = mplock_vaddr + 2 ;
    tail = (unsigned **)(mplock_vaddr + 1);
    send_message(0, DEBUG, mplock_addr, mplock_vaddr + 2, *tail);
    send_message(0, DEBUG, mplock_end_test_loop);
    send_message(0, DEBUG, mplock_buff_count, *tail - (mplock_vaddr+2));
    send_message(0, DEBUG, "Lock/Unlock Test: trace buffer=");
    err = 0;
    bzero(buffer, TRCBUFSIZ);
    loop = TRCBUFSIZ/(number_processors*5) ;
    for ( j = 0; j < number_processors*loop; j++ ) 
    {
	if ( *pt == 0 )
	{
	    err = 1;
            sprintf(tmp_buffer, "%x ", *pt);
	}
	else 
	{
            sprintf(tmp_buffer, "%x ", *pt);
	}
	strcat(buffer, tmp_buffer);
	pt++ ;
    }
    send_message(0, DEBUG, "%s", buffer);
    if ( err )
	send_message(-MPLOCK_FAIL, ERROR, mplock_fail, process_number, cpu);

}

clean_mplock()
{
        close(mplock_fd);
	munlock((char *)mplock_vaddr, mplock_pagesize);
	mplock_created = FALSE;

}
