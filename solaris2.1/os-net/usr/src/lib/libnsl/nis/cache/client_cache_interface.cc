/*
 *	client_cache_interface.cc
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)client_cache_interface.cc	1.6	92/07/14 SMI"

/*
 * Ported from SCCS version :
 * "@(#)client_cache_interface.cc  1.11  91/03/14  Copyr 1988 Sun Micro";
 */


/* The C interface to NisSharedCache  class  functions */


#include <stdlib.h>
#include <syslog.h>
#include <sys/types.h>

#include <rpc/rpc.h>
#include <rpc/types.h>
#include <rpcsvc/nis.h>
#include <rpcsvc/nis_cache.h>
#include "client.h"

/* global structure used by the client routines to access the cache */
static NisBindCache *clientCache = NULL;


extern "C" {

/*
 * Initializes the client cache. Allocates the global data strucuture 
 * NisSharedCache which is used by the other cache routines.
 */

nis_error
__nis_CacheInit()
{
	nis_error status = NIS_SUCCESS;

	if (!clientCache) {
		clientCache = new NisSharedCache(CACHEFILE, &status);
		if (clientCache == NULL || status != NIS_SUCCESS) {
			NisLocalCache *tmp = NULL;
			status = __nis_create_local_cache(&tmp);
		}
	}
	return(status);
}



/*
 * The C interface to NisSharedCache::bindDir()
 * returns a directory structure for a given dir_name. 
 * See also: more details in the comments for NisSharedCache::bind()
 */

nis_error
__nis_CacheBind( char *dir_name, directory_obj *do_p )
{
	nis_error	status;

	if ( (status =  __nis_CacheInit()) != NIS_SUCCESS)
		return(status);
		
	memset( (void*)do_p, 0, sizeof(directory_obj) );
	return ( clientCache->bindDir( dir_name, do_p ));
}



/*
 * The C interface to NisSharedCache::removeEntry()
 * removes an entry from the cache.
 * See also: more details in the comments for NisSharedCache::removeEntry()
 */

bool_t
__nis_CacheRemoveEntry( directory_obj *slistp )
{
	if (__nis_CacheInit() != NIS_SUCCESS)
		return(FALSE);

	return (clientCache->removeEntry( (NisDirCacheEntry*)slistp));
}
	


/*
 * The C interface to NisSharedCache::read_coldstart().
 * It tells the caching system to reinitialize from the coldstart file.
 * sends a message to cachemgr if the cachefile is valid to do this or
 * if local_cache is valid reads in the coldstart on its own.
 */

void
__nis_CacheRestart()
{
	if(__nis_CacheInit() == NIS_SUCCESS)
		clientCache->readColdStart();
}
	


/*
 * The C interface to NisSharedCache::search()
 * searches the cache for a given directory_name
 * See also: more details in the comments for NisSharedCache::search()
 * returns nis_error
 */

nis_error
__nis_CacheSearch( char *dir_name, directory_obj *do_p )
{

	nis_error 	err;

	if ( (err =  __nis_CacheInit()) != NIS_SUCCESS)
		return(err);

	if (clientCache->search(dir_name, 
				(NisDirCacheEntry*)do_p, &err, FALSE) == MISS)
		err = NIS_NOTFOUND;
	return(err);
}


/*
 * The C interface to NisSharedCache::print()
 * dumps the entrire cache on stdout.
 */

void
__nis_CachePrint()
{
	if (__nis_CacheInit() == NIS_SUCCESS)
		clientCache->print();
}



}  /* extern "C" */


extern "C"
bool_t
__nis_CacheAddEntry(fd_result *f_result, NisDirCacheEntry *sp)
{
	if (__nis_CacheInit() != NIS_SUCCESS)
		return(FALSE);
	return( clientCache->addEntry(f_result, sp) );
}

extern "C"
void
__nis_CacheRefreshEntry(char *dir_name)
{
	if (__nis_CacheInit() == NIS_SUCCESS)
		clientCache->refreshEntry(dir_name);
}


/*
 * Creates a local cache. Called when it is detected that the shared
 * cache is no longer valid.
 * 
 * NOTE: This has the side effect of changing the global variable 'clientCache'
 * to point to the local cache so that the next time any of the cache
 * functions are called, the go straight to the local cache.
 */


nis_error 
__nis_create_local_cache(NisLocalCache **lc)
{
	nis_error status;

	if (*lc != NULL)
		return(NIS_SUCCESS);

	if ( (*lc =  new NisLocalCache(LOCAL_CACHE_ENTRIES, &status)) == NULL)  {
		return(NIS_NOMEMORY);
	} else {
		if (status == NIS_SUCCESS)
			clientCache = *lc;
		return(status);
	}
}
