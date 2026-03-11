/* static char sccsid[] = "@(#)cache.h 2.1 90/06/27 Copyr 1986 Sun Micro"; */

/* cache.h */

typedef enum {
	cacheOk,
	cacheBad,
	cacheEmpty,
	cacheBounds,
	cacheFailed,
	cacheOther}
Cache_Status;

typedef struct cache_entry {
	long	key;
	long	last_touched;
	int	x;
	int	y;
	Boolean displayed;
	Appt	*appt;
	struct cache_entry *llink;	/* not available to clients */
	struct cache_entry *rlink;	/* avail to clients for their use */
} Cache_Entry;

typedef struct {
	int errno;
	union {
		Cache_Status status;
		Cache_Entry  *entry;
	} cache_result;
} Cache_Result;

/*	Really this is a two-dimensional array Cache[13][32]
	Had to bust it up to get compiler to allow assignement
	in struct Cache_Head
*/

typedef struct {
	long	begin;
	long	end;
	caddr_t cache;
} Cache;

extern Cache *cache;

extern void cm_cache_insert(/* Cache_Entry *);

extern Cache_Result *cm_cache_delete(/* Tick t */);

extern Cache_Result *cm_cache_lookup(/* Tick */);

extern Cache_Result *cm_cache_lookup_next_larger(/* Tick */);

extern Cache_Result *cm_cache_lookup_next_smaller(/* Tick */);

extern Cache_Result *cm_cache_lookup_range(/* Range *range */);

extern Cache_Status cm_cache_check(/* Cache */);

extern void cm_cache_flush(/* Cache */);

extern Cache_Entry *cm_cache_make_entry();

extern Cache_Entry *cm_cache_make_copy();

extern void cm_cache_destroy_entry(/* Cache_Entry *e */);

extern Boolean cm_cached(/* Tick */);

extern Cache *cm_cache_create();
