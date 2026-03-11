/*
 * @(#)cache.c - Rev 1.7 - 8/26/92
 */

/************************************************************************/
/*									*/
/*   NAME:								*/
/*	MP cache consistency test					*/
/*									*/
/*   DESCRIPTION:							*/
/*      To device an on-line MP cache consistency check requires two    */
/*      or more UNIX processes, each locks to one CPU, to access the    */
/*      same PHYSICAL page such that change made by one process will    */
/*      be reflected in the other process(es). The following steps      */
/*      shows how this is achieved.                                     */
/*                                                                      */
/*      (1) Process locks to one CPU                                    */
/*      (2) Process allocates a page of virtual memory                  */
/*          (so it is cacheble)                                         */
/*      (3) issue mmap() to declare SHARED                              */
/*      (4) Locks this page into memory(so mapping wouldn't go away)    */
/*      (5) Fork children processes, each locks to another CPU          */
/*                                                                      */
/*      MP cache consistency test consists of single cache line test    */
/*      and multiple cache line test.                                   */
/*                                                                      */
/*      Single cache line test:                                         */
/*              |<--------  32 bytes  --------->|                       */
/*              ---------------------------------                       */
/*              |byte|                          |                       */
/*              ---------------------------------                       */
/*                                                                      */
/*      (1) Each CPU set write pointer to first byte in the cache       */
/*      (2) Each CPU wait for its ordinal number(0,-1,2,-3,4...)        */
/*          to come, when it comes, increment and negate the content    */
/*      (3) Increment the write pointer to the next byte in the cache   */
/*          line.                                                       */
/*      (4) Repeat until all 32 bytes are tested.                       */
/*                                                                      */
/*      Multiple cache line test:                                       */
/*                                                                      */
/*              |<--------  32 bytes  --------->|                       */
/*              ---------------------------------                       */
/*      write ->| word |                        |                       */
/*              ---------------------------------                       */
/*              | word |                        |                       */
/*              ---------------------------------                       */
/*              | word |                        |                       */
/*              ---------------------------------                       */
/*              | word |                        |                       */
/*              ---------------------------------                       */
/*      (1) Each CPU set write pointer to beginning of first line       */
/*      (2) Each wait its ordinal number to come up                     */
/*      (3) When it comes, increment and negate the content             */
/*      (4) Increment the write point to the first word in the NEXT     */
/*          cache line                                                  */
/*      (5) Repeat (1)-(4) until all lines has be tested                */
/*                                                                      */
/*                                                                      */
/************************************************************************/
static char sccsid[] = "@(#)cache.c - Rev 1.7 - 8/26/92";
#include <stdio.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include "mptest.h"
#include "mptest_msg.h"
#include "sdrtns.h"

extern int number_processors;
extern int errno;
extern char *sys_errlist[];

int mem_opened;
static int cache_test_fd, ordinal;
static char *vaddr; 
static char *wrtptr;

setup_cache_consistency_test()
{
 
    func_name = "setup_cache_consistency_test";
    TRACE_IN
 
    /* create cachable page */
    vaddr = (char *)valloc(CACHE_BLOCK);
 
    mem_opened = FALSE;

    if ((cache_test_fd = open("/dev/zero", O_RDWR)) < 0)
    {
        send_message(-OPEN_MEM_ERR, ERROR, open_mem_err);
    }
    else
        mem_opened = TRUE;
 
    /* map a page to physical memory */
    if ((mmap(vaddr, 512, PROT_READ | PROT_WRITE,
        MAP_FIXED | MAP_SHARED,
        cache_test_fd, (off_t)0)) == (caddr_t)-1)
    {
        send_message(-MMAP_ERR, ERROR, mmap_err, "Cache Consistency Test");
    }
 
    /* lock down a page to physical memory */
    mlock(vaddr, CACHE_BLOCK);
 
    memset(vaddr, 0x8f, CACHE_BLOCK);
    wrtptr = vaddr;
    *wrtptr = 0x7f;	/* initialize to an impossible value */
 
    TRACE_OUT
}

ready_go()
{
    sleep(5);
    ordinal = 0 ;
    *wrtptr = 0;	/* initialize to an impossible value */
}

one_cache_line_test(process_number, cpu_mask)
int process_number; 
unsigned cpu_mask;
{

    int lines, v;
    unsigned cpu;
    int x ;
    int tmp;

    tmp = process_number ;
    while (tmp--) ordinal = rotate(number_processors,ordinal);

    lines = CACHE_LINE;

    cpu = cpumask_to_cpunum(cpu_mask);

    send_message(0, VERBOSE, single_cache_test_start, process_number, cpu);

    while (lines--)
    {
        while (*wrtptr != ordinal)
	{
	  x = 100;
	  while (x--);
	}

        v = rotate(number_processors, ordinal);

        if ( v )
        {      /* not the last cpu */
            *wrtptr = v ;
            wrtptr++;
        }
        else            /* last cpu */
        {
                /*send_message(0, DEBUG, next_single_line_cache);*/
                wrtptr++;
                *wrtptr = v ;
        }
    }
    send_message(0, VERBOSE, single_cache_test_end, process_number, cpu);
    exit(0);
}

multi_cache_line_test(process_number, cpu_mask)
int process_number; 
unsigned cpu_mask;
{
    int lines, v, n;
    unsigned cpu;
    int tmp;

    tmp = process_number ;
    while (tmp--) ordinal = rotate(number_processors,ordinal);
 
    lines = n = number_processors;
    cpu = cpumask_to_cpunum(cpu_mask);

    send_message(0, VERBOSE, multi_cache_test_start, process_number, cpu);

    while (lines--)
    {
        while (*wrtptr != ordinal);


        v = rotate(n, ordinal);
        n = number_processors;

        if ( v )       /* not the last cpu */
        {
            *wrtptr = v ;
            wrtptr += (CACHE_LINE/sizeof(int)) ;
        }
        else            /* last cpu */
        {
            wrtptr += (CACHE_LINE/sizeof(int)) ;
            *wrtptr = v ;
        }
    }
    send_message(0, VERBOSE, multi_cache_test_end, process_number, cpu);
    exit(0);
}

clean_cache()
{
	close(cache_test_fd);
	munlock(vaddr, CACHE_BLOCK);

}
