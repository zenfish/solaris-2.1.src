/*
 *	client.h
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)client.h	1.7	92/07/14 SMI"

#ifndef _CACHE_CLIENT_H
#define _CACHE_CLIENT_H

#include "../gen/nis_clnt.h"
#include "dircache.h"

#ifdef TDRPC
#define	FREETYPE (char *)
#else
#define FREETYPE (void *)
#endif

class NisBindCache {
      public:

	void *operator new (size_t bytes)
	  { return calloc (1, bytes); }
	void operator delete (void *arg)
	  { (void) free(FREETYPE arg); }
	
	// get the NisDirCacheEntry for the name (char*). If entry not in cache 
	// it talks to NIS servers iteratively till it gets the desired server 
	// and updates the cache.
	
	nis_error 	bindDir(char*, directory_obj*);	

	// add entry in the cache
	virtual bool_t 	addEntry(fd_result*, NisDirCacheEntry*); 
	   
	// remove the entry
	virtual bool_t 	removeEntry(NisDirCacheEntry *);             

	// refresh the entry
	virtual void 	refreshEntry(char *dir_name);
	   

	// search for dirName, return neareast entry
	virtual	pc_status search(char *dirName, 
			 NisDirCacheEntry *returnEntry, 
			 nis_error *error, 
			 bool_t prefixOnly);
	
	// reinitialize from coldstart file
	virtual bool_t 	readColdStart();			

	   
	// print the cache
	virtual void  	print(); 			
	
};


struct local_entry {
	NisDirCacheEntry 	*centry;        // the cache entry
	char 			**brokenName;   // broken up name stored in a array of char*
	int 			levels;         // levels in the name
	long 			expTime;        // absolute expiry time in secs
};

#define LOCAL_CACHE_ENTRIES 35




class NisLocalCache : public NisBindCache {
	
      public: 
	
	// construct a local cache with size of maxentries
	NisLocalCache(int maxentries , nis_error *status);

	
	// add request to the cache mgr 
	bool_t 		addEntry (fd_result*, NisDirCacheEntry*);

	// remove Entry from cache
	bool_t 		removeEntry(NisDirCacheEntry*);             

	// refresh the entry
	void 		refreshEntry(char *dir_name);
	
	// search for a given dirName, return nearest entry
	pc_status 	search(char *dirName, 
			       NisDirCacheEntry *returnedEntry, 
			       nis_error *error, 
			       bool_t prefixOnly);
	
	bool_t 		readColdStart();
	
	// print the local cache
	void 		print();			

      private:
	
	// LRU cache
	local_entry 	**entp;
	short 		max;
	short 		filled;
	
	void 		adjustLru(int entry_to_adjust);           
	inline void 	freeLocalEntry(int entry, bool_t reuse);
	
};







class NisSharedCache:  public  NisDirCache, public NisBindCache {

      public: 
	   
	NisSharedCache (char*, nis_error *status);
	
	bool_t 		add (NisDirCacheEntry *);
	
	// add entry in the cache
	bool_t 		addEntry (fd_result*, NisDirCacheEntry*); 
	
	// remove the entry
	bool_t 		removeEntry(NisDirCacheEntry*);             
	
	// refresh the entry
	virtual void 	refreshEntry(char *dir_name);

	// search for dirName, return neareast entry
	pc_status 	search(char *dirName, 
			       NisDirCacheEntry *returnEntry, 
			       nis_error *error, 
			       bool_t prefixOnly);
	
	// reinitialize from coldstart file
	bool_t 		readColdStart();			
	
	// print the cache
	void  		print(); 			
	
	
      private:
	
	// used to detect changes in size of map file
	int 			lastSize;	

	// pointer to local (in memory cache) if nis_cachemgr is not running 	
	NisLocalCache* 		lCache;   

	// CLIENT handle for cache manager 	   	
	CLIENT* 		cacheclnt;

	// get a CLIENT handle to the cachemgr 
	CLIENT* 		getCacheHandle();		

	// (re)maps the cache file 
	bool_t remap();

	// construct the semaphores 
	bool_t lock_constr();
	
};
	   

nis_error __nis_create_local_cache(NisLocalCache **);



#endif _CACHE_CLIENT_H


