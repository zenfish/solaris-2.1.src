#ifndef lint
static  char sccsid[] = "@(#)cache.c 2.2 91/02/25 Copyr 1991 Sun Microsystems, Inc.";
#endif

/* cache.c */

#include <stdio.h>
#include <rpc/rpc.h>
#include "util.h"
#include "timeops.h"
#include "appt.h"
#include "tree.h"
#include "cache.h"

Cache *cache;

static caddr_t
cm_cache_get_key(data)
	caddr_t data;
{
	Cache_Entry *e = (Cache_Entry *)data;
	return((caddr_t)e->key);
}

static Comparison 
cm_cache_compare(key, data)
	long key; caddr_t data;
{
	long k = key;
	Cache_Entry *e = (Cache_Entry *)data;
	if (k < e->key) return(less);
	if (k > e->key) return(greater);
	return(equal);
}

extern void
cm_cache_insert(e)
	Cache_Entry *e;
{
	(void) rb_insert(cache->cache, (caddr_t)e, (caddr_t)e->key);
}


extern Cache_Result * 
cm_cache_delete(t)
	Tick t;
{
	static Cache_Result res;
	Cache_Entry *p=NULL, *sentinel=NULL;
	Rb_tree *rb = (Rb_tree *)cache->cache;
	Node *n = NULL;
	
	res.errno=0;
	if (!cm_cached(t) || (n = rb_delete(rb, t))==NULL) {
		res.errno=1;
		res.cache_result.status=cacheBounds;
	}
	else {
		res.cache_result.entry = (Cache_Entry *)n->data;
		free(n);
	}
	return(&res);
}

extern Boolean
cm_cached(t)
	Tick t;
{
	Boolean in = true;
	if (t < cache->begin || t > cache->end) {
		in = false;
	}
	return(in);
}

Cache_Entry *
cm_cache_make_entry()
{
	Cache_Entry *e;
	e = (Cache_Entry *) ckalloc(sizeof(Cache_Entry));
	e->key = 0;
	e->last_touched = 0;
	e->x = 0;
	e->y = 0;
	e->displayed = false;
	e->appt = NULL;
	e->llink = ((Cache_Entry *)NULL);
	return(e);
}

Cache_Entry *
cm_cache_make_copy(o)
	Cache_Entry *o;
{
	Cache_Entry *e;
	e = (Cache_Entry *) ckalloc(sizeof(Cache_Entry));
	e->x = o->x;
	e->y = o->y;
	e->last_touched = o->last_touched;
	e->displayed = o->displayed;
	e->key = o->key;
	e->appt = copy_appt(o->appt);
	e->llink = ((Cache_Entry *)NULL);
	e->rlink = ((Cache_Entry *)NULL);
	return(e);
}

void
cm_cache_destroy_entry(e)
	Cache_Entry *e;
{
	if (e==NULL) return;
	if (e->appt != NULL) {
		destroy_appt(e->appt);
		e->appt=NULL;
	}
	(void) free(e);
}


void
cm_cache_flush()
{
	long k=0;
	Cache_Entry *e=NULL;
	Node *n=NULL;

	e = (Cache_Entry *)rb_lookup_next_larger(cache->cache, k);
	while (e != NULL) {
		n = rb_delete(cache->cache, e->key);
		k = e->key;
		cm_cache_destroy_entry((Cache_Entry *)n->data);
		n->data=NULL;
		free(n);
		n=NULL;
		e = (Cache_Entry *)rb_lookup_next_larger(cache->cache, k);
	}
	cache->cache=NULL;
}

Cache_Result *
cm_cache_lookup(t)
	Tick t;
{
	static Cache_Result res;
	int i, j;
	Cache_Entry *e=NULL;
	
	res.errno=0;

	if (!cm_cached(t)) {
		res.errno=1;
		res.cache_result.status=cacheBounds;
	}
	else {
		res.cache_result.entry = (Cache_Entry *)rb_lookup(cache->cache, t);
	}
	return(&res);
}

Cache_Result *
cm_cache_lookup_range(r)
	Range *r;
{
	static Cache_Result res;
	int i, j;
	int key1, key2;
	int m1, m2;
	int d1, d2;
	Cache_Entry **ilp, *p;
	Rb_tree *rb;

	/* NULL parameter */
	if (r==NULL) {
		res.errno=1;
		res.cache_result.status=cacheOther;
		return(&res);
	}

	res.errno=0;

	/* out of cache bounds? */
	if (!cm_cached(r->key1) || !cm_cached(r->key2)) {
		res.errno=1;
		res.cache_result.status=cacheBounds;
		return(&res);
	};

	key1 = r->key1;
	key2 = r->key2;
	rb = (Rb_tree *)cache->cache;
	
	res.cache_result.entry=NULL;
	ilp = &res.cache_result.entry;
	p = (Cache_Entry *) rb_lookup_next_larger(rb, key1);
	while ((p != NULL && p->key < key2)) {
		*ilp = p;
		ilp = &((Cache_Entry*)p->rlink);
		p = (Cache_Entry *) rb_lookup_next_larger(rb, p->key);
	}
	if (ilp != NULL) {
		(*ilp)=NULL;
	}
	return(&res);
}

extern Cache *
cm_cache_create()
{
	cache = (Cache *) ckalloc(sizeof(Cache));
	cache->begin = 0;
	cache->end = 0;
	cache->cache = (caddr_t)
		rb_create(cm_cache_get_key, cm_cache_compare);
	return(cache);
}
