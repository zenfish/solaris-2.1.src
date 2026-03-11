/*
 * @(#)shmem.c - Rev 1.14 - 9/18/92
 */

/************************************************************************/
/*									*/
/*   NAME:								*/
/*	MP shared memory test	         				*/
/*									*/
/*   DESCRIPTION:							*/
/*   A shared memory buffer is divided into N contiguous chunks, where  */
/*   N is the number of CPUs participating in the test.  Each CPU is    */
/*   assigned a unique chunk based upon it's ID (1-N).  This test has   */
/*   two subtests.  First, aach CPU writes into its own data chunk and  */
/*   read from its own chunk. Second subtest, each CPU writes into its  */
/*   own data chunk and read the next CPU's data chunk rather than its  */
/*   own.                                                               */
/*                                                                      */
/*      (1) Process locks to one CPU                                    */
/*      (2) Create a shared memory segment                              */
/*      (3) Divide a shared memory segment into N contiguous chunks     */
/*      (4) Fork children processes, each locks to another CPU          */
/*      (5) Lock its chunk for writing                                  */
/*	(6) Each process or processor writes data into its memory chunk */
/*      (7) Each process reads data from its memory chunk               */
/*      (8) Release the lock                                            */
/*      (9) Lock its chunk for writing                                  */
/*	(10) Each process or processor writes data into its memory chunk*/
/*      (11) Each process reads data from the next CPU's data chunk     */
/*      (12) Release the lock                                           */
/*                                                                      */
/************************************************************************/
static char sccsid[] = "@(#)shmem.c - Rev 1.14 - 9/18/92";
#include <stdio.h>
#include <fcntl.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/ioctl.h>
#include "mptest.h"
#include "mptest_msg.h"
#include "sdrtns.h"

#define DONE_WRITING 1

extern int mask;
extern int number_processors;
extern int errno;
extern char *sys_errlist[];

int shmem_created;
static int shmem_id, shmem_fd;
static int shmem_pagesize, chunk_size;
static char *shmem_addr; 

int
get_ordinal(cpu_mask)
unsigned cpu_mask;
{
    int i = 0;
    unsigned temp_mask, temp_cpumask;

    temp_mask = mask;
    temp_cpumask = cpu_mask;
    while (1)
    {
        if ( (temp_mask % 2))
        {
            if ( temp_cpumask %2 )
                return(i);
            i++;
        }   
        temp_cpumask /= 2;
        temp_mask /= 2;
    }
}

setup_shmem_test()
{
    key_t shmem_key = 10;

    func_name = "setup_shmem_test";
    TRACE_IN
 
    /* create cachable page */
    shmem_pagesize = number_processors * getpagesize(); 

    /* Create a memory segment */
    if ((shmem_id = shmget(shmem_key, shmem_pagesize, IPC_CREAT | 0777)) == -1)
    {
        send_message(-SHMGET_ERR, ERROR, shmget_err, sys_errlist[errno]);
        exit(1);
    }
    else
    {
        shmem_created = TRUE;
    }
       
    if (shmem_created)
        if ((shmem_addr = (char *) shmat(shmem_id, (char *)0, 0)) == NULL)
	    send_message(-SHMAT_ERR, ERROR, sys_errlist[errno]);
 
    /* chunk size is shared memory pagesize !!! IN TERMS OF unsigned !!! */
    chunk_size = getpagesize()/sizeof(unsigned);

    /* initialize its own data chunk before writing */
    init_chunk(shmem_addr, shmem_addr + shmem_pagesize);

    TRACE_OUT
}


shmem_test(process_number, cpu_mask)
int process_number;
unsigned cpu_mask;
{
    unsigned cpu;

    func_name = "shmem_test";
    TRACE_IN

    cpu = cpumask_to_cpunum(cpu_mask);

    send_message(0, VERBOSE, shmem_start, process_number, cpu);


    /* each processor writes and reads its own data chunk */
    write_shmem(process_number, cpu_mask);
    read_shmem(process_number, cpu_mask, 1);
    sleep(1);

    /* and reads processor n+1's data chunk */
    read_shmem(process_number, cpu_mask, 2);
  
    send_message(0, VERBOSE, shmem_end, process_number, cpu);

    TRACE_OUT
    _exit(0);
}



write_shmem(process_number, cpu_mask)
int process_number;
unsigned cpu_mask;
{

    unsigned cpu;
    unsigned *curr_addr, *wrtptr;
    char buffer[25000], tmp_buffer[10];

    func_name = "write_shmem";
    TRACE_IN

    /* get processor number */
    cpu = get_ordinal(cpu_mask);

    wrtptr = (unsigned *)(shmem_addr + sizeof(unsigned)*(cpu * chunk_size));

    /* each processor write into its private memory chunk */
    curr_addr = wrtptr;

    /* initialize its own data chunk before writing */
    /*init_chunk(curr_addr, curr_addr + chunk_size);*/

    send_message(0, DEBUG, shmem_write, process_number, cpu, cpu);

    while (curr_addr < (wrtptr+chunk_size)) 
    {
	*curr_addr = cpu_mask;

        /* store data in buffer */
	if (debug) 
	{ 
	    sprintf(tmp_buffer, "%d ", *curr_addr);
            strcat(buffer, tmp_buffer);
	} 
        curr_addr++;
    }
    send_message(0, DEBUG, "END: write cycle: wrtptr=%x,cpu_mask=%d\n",wrtptr,cpu_mask);

    TRACE_OUT
}

init_chunk(start, end)
unsigned *start;
unsigned *end;
{

    unsigned *current;

    current = start;
    while (current < end)
    {
        *current = 0xffff;
        current++;
    } 
}

static char buffer[25000], tmp_buffer[10];

read_shmem(process_number, cpu_mask, test_case)
int process_number;
unsigned cpu_mask; 
int test_case;
{
    unsigned *curr_addr, *lastwpt, *wrtptr;
    unsigned cpu, nextbitmsk, next_cpu, logical_cpu;

    func_name = "read_shmem";
    TRACE_IN

    logical_cpu = cpumask_to_cpunum(cpu_mask);
    cpu = get_ordinal(cpu_mask);

    /*
    if ( !buffer )
	buffer = (char *)calloc(10*chunk_size,1);
    */
    buffer[0] = 0 ;
    if (test_case == 1)
    {
        wrtptr = (unsigned *)(shmem_addr + sizeof(unsigned)*(cpu * chunk_size));

        send_message(0, DEBUG, shmem_read, process_number, cpu, cpu);

        curr_addr = wrtptr;
        send_message(0, DEBUG, "BEGIN: read cycle: wrtptr=%x,cpu_mask=%d\n",wrtptr,cpu_mask);
        while (curr_addr < (wrtptr+chunk_size))
        {
            /* store data in buffer */
	    if (debug) 
	    { 
	        sprintf(tmp_buffer, "%d ", *curr_addr);
                strcat(buffer, tmp_buffer);
	    }
            if (*curr_addr != cpu_mask)
                send_message(-SHMEM_FAIL, ERROR, shmem_fail, process_number, logical_cpu, *curr_addr, curr_addr, cpu_mask);
            curr_addr++;
        }
        send_message(0, DEBUG, "END: read cycle: wrtptr=%x,cpu_mask=%d\n",wrtptr,cpu_mask);
    }

    if (test_case == 2) 
    {
        nextbitmsk = getnextbitmsk(mask, cpu_mask); 
        next_cpu = get_ordinal(nextbitmsk); 

        wrtptr = (unsigned *) (shmem_addr + sizeof(unsigned)*(next_cpu * chunk_size));
        send_message(0, DEBUG, shmem_read, process_number, cpu, next_cpu);

        lastwpt = wrtptr + (chunk_size-1);

        curr_addr = wrtptr;

 	while ( *lastwpt == 0xffff );

        while (curr_addr < (wrtptr + chunk_size))
        {
            /* store data in buffer */
	    if (debug) 
	    { 
	        sprintf(tmp_buffer, "%d ", *curr_addr);
                strcat(buffer, tmp_buffer);
	    }
            while (*curr_addr != nextbitmsk)
                send_message(-SHMEM_FAIL, ERROR, shmem_fail, process_number, logical_cpu, *curr_addr, curr_addr , nextbitmsk);

            curr_addr++;
        }
	send_message(0, DEBUG, shmem_read_buf, buffer);

    }

    TRACE_OUT
}

clean_shm()
{
	shmdt(shmem_addr);
	shmctl(shmem_id, IPC_RMID, (struct shmid_ds *)0);
}
