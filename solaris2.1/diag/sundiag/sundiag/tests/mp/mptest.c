/*
 * @(#)mptest.c - Rev 1.16 - 8/27/92
 */
/***************************************************************************
 mptest
        This test covers the follwing functional tests:
        1) checks lock/unlock  
        2) checks I/O data path consistency
        3) checks shared memory consistency
        4) checks cache data consistency

****************************************************************************/

static char sccsid[] = "@(#)mptest.c - Rev 1.16 - 8/27/92";
#include <stdio.h>
#include <errno.h>
#include <sys/signal.h>
#include <fcntl.h>
#ifdef SVR4
#include <sys/mem.h>
#else
#include <sun/mem.h>
#endif SVR4
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/ipc.h>
#include "mptest.h"
#include "mptest_msg.h"
#include "sdrtns.h"
#include "../../../lib/include/libonline.h" /* sundiag standard include file */


extern char *sys_errlist[];
extern int mplock_created, lock_unlock() ;	/* for lock test */
extern int io_testfile_create, io_test() ; 	/* for iotest */
extern int shmem_created, shmem_test() ;	/* for shmem test */
extern int mem_opened, one_cache_line_test() ;/* for cache test */
extern int multi_cache_line_test();

unsigned mask;
int number_processors;

static int process_id;
static int n_spawned ;
static int num_err ;
static int selection_tests, number_test;
static int stopped_child_pid, child_pid[30];
 
main(argc, argv)
int argc;
char *argv[];
{

    extern int process_mptest_args(), routine_usage();

    versionid = "1.11";
    func_name = "main";

    test_init(argc, argv, process_mptest_args, routine_usage, test_usage_msg);
    device_name = "mp";

    option_error();

    mp_test(selection_tests);

    /* only parent print test:  Stopped sucessfully */
    if (process_id) 
    {
        clean_up();
        test_end();
    }

    exit(0);
}

process_mptest_args(argv, arrcount)
char *argv[];
int arrcount;
{
    func_name = "process_mptest_args";
    TRACE_IN


    /* initialize the arguments variable */
    if ( (mask = get_grandmask()) == 0 ) 
    {
        send_message(-NOT_MP_SYSTEM, ERROR, not_mp_system);
    } 

    if (strncmp(argv[arrcount], "T=", 2) == 0) 
    {
        selection_tests = atoi(&argv[arrcount][2]);
        TRACE_OUT
        return(TRUE);
    }
    else if (strncmp(argv[arrcount], "C=", 2) == 0)
    {
        mask = atoi(&argv[arrcount][2]);
        TRACE_OUT
	return(TRUE);
    }
    else 
    {
        TRACE_OUT
        return(FALSE);
    }

}

option_error()
{
    func_name = "default_args";
    TRACE_IN

    if ((number_processors = get_number_processors(mask)) < 2) 
    { 
        send_message(-CANNOT_RUN_MP, ERROR, cannot_run_mp); 
    }

/*    if (processors(mask) > get_grandmask())
    {
	send_message(-EXCEED_NUM, ERROR, exceed_num); 
    } */

    if (selection_tests == 0)
    {
	send_message(-SUBTEST_SELECT_ERR, ERROR, subtest_select_err);
    }

    TRACE_OUT

}

mp_test(selection_tests)
int selection_tests;
{
    int bit, i;

    func_name = "mp_test";
    TRACE_IN

    /* Initialize */
    number_test = 0;
    
    for (bit = 1, i = 0; i < 4; bit <<= 1, i++) 
    {
        if (selection_tests & bit) 
        {
	    switch (i) 
            {
	    case 0:
                setup_mplock();
		spawn_processes(lock_unlock);
		get_set_go();
		if (wait_processes())
		{
	            clean_up();
		    exit(-CHILD_FAIL);
		}
           	print_trace_buffer();
		sleep(2);
                break;

	    case 1:
		setup_io_test();
		spawn_processes(io_test);
		if (wait_processes())
		{
	            clean_up();
		    exit(-CHILD_FAIL);
		}
		sleep(2);
                break;

            case 2:
		/* Setup for shared memory test */
		setup_shmem_test(number_processors);
		spawn_processes(shmem_test);
		if (wait_processes())
		{
	            clean_up();
		    exit(-CHILD_FAIL);
		}
		sleep(2);
                break;

            case 3:
            	/* Setup for cache consistency test */
                setup_cache_consistency_test();
		spawn_processes(one_cache_line_test);
		ready_go();
		if (wait_processes())
		{
	            clean_up();
		    exit(-CHILD_FAIL);
		}
		spawn_processes(multi_cache_line_test);
		ready_go();
		if (wait_processes())
		{
	            clean_up();
		    exit(-CHILD_FAIL);
		}
		sleep(2);
                break;
	    default:
		send_message(-NUMBER_TESTS_ERR, ERROR, number_tests_err);
		break;
            }

            /* Count the number of tests: mplock, I/O, shared memory and cache test */
            number_test++;
        }
    }    

    TRACE_OUT
}

/*
 *	spawn_process(func) : this function will fork itself n times
 *	and run func in each child process.
 *	the value of n is the number of bits set in the global 'mask'
 */
int
spawn_processes(func)
int (*func)();
{
    int i, number_processes ;
    unsigned bit_mask;

    func_name = "spawn_processes";
    TRACE_IN

    n_spawned = 0 ;
    bit_mask = 0;
    for (i = 0; i < number_processors; i++) 
    {
        bit_mask = getnextbitmsk(mask, bit_mask);
        switch(process_id = fork()) 
        {
            case -1:
		/****
		XXX - should gracefully show-down: kill all already-forked
 			processes before send_message() call clean-up()
			while release all resources.
		 ****/
                send_message(-FORK_ERR, ERROR, fork_err, sys_errlist[errno]);
                break;
            case 0: /* child process */
                assign_process_to_processor(bit_mask);
		(*func)(i,bit_mask);
                break;

            default: /* parent process */
		child_pid[i] = process_id;
		n_spawned++;
		break;
        }
    }    
    TRACE_OUT
}

int
wait_processes()
{
    int j, *status, st;

    func_name = "wait_processes";
    TRACE_IN

    num_err = 0;

    /* Kill processes */
    if (process_id != 0) 
    {
        while ( more_children() )
	{
            if (stopped_child_pid = wait(&status))
            {
                if (status != 0) num_err++;
		if (stopped_child_pid > 0)
		{
		    cancel_children(stopped_child_pid);
		}
            }
        }
        return(num_err);
    }
    else
    {
	TRACE_OUT
	return(0);
    }

}

int
more_children()
{
    int i;

    for (i=0; i<n_spawned; i++)
        if (child_pid[i] != 0) 
	    return(1);
    return(0);
}

cancel_children(pid)
int pid ;
{
    int i;

    for (i = 0; i < n_spawned ; i++) {
	if (child_pid[i] == pid )
	    child_pid[i] = 0 ;
    }
	
}

kill_children()
{
    int i;

    for (i = 0; i < n_spawned ; i++)
    {
	if (child_pid[i] != 0 )
	{
    	    send_message(0,VERBOSE,"kill %d",child_pid[i]);
	    if ( kill(child_pid[i], SIGKILL) < 0 )
    		send_message(0,VERBOSE,"kill not good:%d",errno);
	    child_pid[i] = 0 ;
	}
    }
}

routine_usage()
{
    func_name = "routine_usage";
    TRACE_IN

    send_message(0, CONSOLE, routine_msg, test_name);
 
    TRACE_OUT
}

clean_up()
{
    func_name = "clean_up";
    TRACE_IN

    if ( process_id )
    {
	kill_children();
    }
    /* Unmaps the shared memory segment from address space */
    if (shmem_created == TRUE)
	clean_shm();

    /* Unmaps a page from address space */
    if (mplock_created == TRUE)
	clean_mplock();

    /* Remove test file */
    if (io_testfile_create == TRUE) 
	clean_io();

    /* unlock the memmory for cache consistency test */
    if (mem_opened)
	clean_cache();

    TRACE_OUT
}

assign_process_to_processor(bit_mask)
unsigned bit_mask;
{

    func_name = "assign_process_to_processor";
    TRACE_IN

    lock2cpu(&bit_mask);
    getcpu(&bit_mask);
    TRACE_OUT
}
