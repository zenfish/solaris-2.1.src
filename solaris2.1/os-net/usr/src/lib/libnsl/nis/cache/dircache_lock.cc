/*
 *	dircache_lock.cc
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)dircache_lock.cc	1.5	92/07/14 SMI"

/*
 * Ported from SCCS Version :
 * "@(#)dircache_lock.cc  1.6  91/03/19  Copyr 1991 by Sun Micro";
 *
 *
 * dircache_lock.cc:
 * Routines to do reader/writer locking on the cache file.  
 * use system V semaphores
 * 
 * 2 semaphore array's:
 *     'sem_writer' to do help do exclusive locking by the cachemgr when 
 *     it wants to update the cachefile. It is MODIFY only by the creater 
 *     i.e. root (who runs nis_cachemgr).
 *     2 semaphores in sem_writer array
 *        [0] - set if the cachemgr is running. It is automatically unset 
 *              if the cachemgr crashes as SEM_UNDO flag is set on the 
 *              operation to set this semaphore.
 *        [1] - set if manager wants exlusive access to the file. 
 *              Clients wait on this semaphore to go to 0 before accessing 
 *              the cachefile.
 *
 *     'sem_reader' is modfiable by eveyrbody and is set whenever a process 
 *     is reading the cachefile. Clients increment this when they enter the 
 *     cache file and decrement this when the exit the cachegile. SEM_UNDO 
 *     flag is set on these operations so that if the client crashes 
 *     while accessing the cache file this will autoimatically decrement the 
 *     semaphore.
 */


#include <unistd.h>
#include <sys/fcntl.h>
#include <sys/file.h>
#include <rpcsvc/nis.h>
#include <sys/stat.h>
#include <errno.h>
#include "client.h"

static int decrement_reader(int sem_reader);



int
NisDirCache :: lock_shared()
{
	struct sembuf buf;

	if (sem_reader == -1 || sem_writer == -1)
		return(-1);

	if (!isMgrUp())
		return(-1);

	/* ALORITHM:
	 * again:
	 *     block on  MGR_EXCL flag to be 0 in sem_writer
	 *     increment reader count, in sem_reader
	 *     check on  MGR_EXCL flag to be 0 in sem_writer
	 *    if it is 0 
	 *         proceed.
	 *    else
	 *        decrement reader count, in sem_reader
	 *        goto again;
	 */

	   

      again:

	// block on  MGR_EXCL flag to be 0 in sem_writer 
	buf.sem_num = NIS_SEM_MGR_EXCL;
	buf.sem_op = 0;
	buf.sem_flg = 0;

	if ( semop(sem_writer, &buf, 1) == -1)
		return(-1);
	
	// increment reader count, in sem_reader 
	buf.sem_num = NIS_SEM_READER;
	buf.sem_op = 1;
	buf.sem_flg = SEM_UNDO;
	if ( semop(sem_reader, &buf, 1) == -1) 
		return(-1);
	

	// test (don't block) on  MGR_EXCL flag to be 0 in sem_writer 
	buf.sem_num = NIS_SEM_MGR_EXCL;
	buf.sem_op = 0;
	buf.sem_flg = IPC_NOWAIT;
	
	if ( semop(sem_writer, &buf, 1) == -1) {
		if (errno == EAGAIN) {
			// cachemanager has set the excl flag indicating it
			// wants to write
			// decrement reader count, in sem_reader
			// goto again;
			if (decrement_reader(sem_reader) != 0) 
				return(-1);
			goto again;
		} else {
			// some other failure 
			//decrement reader and return
			decrement_reader(sem_reader);
			return(-1);
		}
	}
	return(0);
}




int
NisDirCache :: unlock_shared()
{
	if (sem_reader == -1)
		return(-1);

	decrement_reader(sem_reader);
	return(0);
}





bool_t
NisDirCache :: isMgrUp()
{
	ushort w_array[NIS_W_NSEMS];
	union semun semarg;

	if (sem_reader == -1 || sem_writer == -1)
		return(FALSE);

	semarg.array = w_array;
	if ( semctl(sem_writer, 0, GETALL, semarg) == -1) 
		return(FALSE);
	
	if (w_array[NIS_SEM_MGR_UP] == 0) {
		// cache manager not running 
		return(FALSE);
	}
	return (TRUE);
}





static int
decrement_reader( int sem_reader )
{
	struct sembuf buf;

	// decrement the reader semaphore 
	// should do a non blocking decrement!! XXX
	buf.sem_num = NIS_SEM_READER;
	buf.sem_op = -1;
	buf.sem_flg = SEM_UNDO | IPC_NOWAIT;

	if ( semop(sem_reader, &buf, 1) == -1) 
		return(-1);
	return(0);
}






void 
__nis_print_sems(int sem_writer, int sem_reader)
{
	int i;
	ushort w_array[NIS_W_NSEMS];
	ushort r_array[NIS_R_NSEMS];
	union semun semarg;


	if ( __nis_debuglevel <=2 )
		return;

	// cache_manager (writer) semaphores 
	semarg.array = w_array;
	if ( semctl(sem_writer, 0, GETALL, semarg) == -1) {
		syslog(LOG_ERR, "nis_print_sems: semctl GETALL failed");
		return;
	} 
	for (i = 0; i < NIS_W_NSEMS; i++)
		printf("sem_writer[%d] = %d\n", i, w_array[i]);


	// reader 
	semarg.array = r_array;
	if ( semctl(sem_reader, 0, GETALL, semarg) == -1) {
		syslog(LOG_ERR, "nis_print_sems: semctl GETALL failed");
		return;
	} 
	for (i = 0; i < NIS_R_NSEMS; i++)
		printf("sem_reader[%d] = %d\n", i, r_array[i]);
}





