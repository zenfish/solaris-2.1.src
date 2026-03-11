#ident "@(#)name.c	24.7 92/01/27 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <NeWS/PostScript.h>
#include <nucleus/account.h>

/*
 *	PostScript keyword handling.
 */

extern char *malloc();

char *pagemalloc(); /* REMIND: may not need this for new mem allocator */
#define pagefree(p)		free(p)	/* REMIND: temporary */

struct name_hash_table *name_hash_table = 0;
unsigned int name_hash_table_size = 0;

/*
 * Virtual page size. Shouldn't need attention unless the current
 * machine's virtual page size is greater than defined below. 
 */
#define PAGE_SHIFT		13
#define VIRTUAL_PAGESIZE	(1 << PAGE_SHIFT)
/*
 * Given nbytes as input, return the round-up to the next virtual page.
 * Caveat: doesn't work if n is zero.
 */
#define PAGE_ROUNDUP(n)		((n + VIRTUAL_PAGESIZE - 1) >> PAGE_SHIFT)

/*
 * Emperically derived value: No. bytes needed for name strings for server
 * init. Value will be rounded up to nearest virtual page multiple.
 */
#define INITIAL_STRING_TABLE_SIZE	36000

/*
 * Emperically derived value: make name hash table big enough to
 * to avoid growth during initialization.
 */
#define INITIAL_HASH_TABLE_SIZE		8000
/*
 *Grow hashtable if > than this percent
 */
#define HASH_TABLE_MAX_PERCENT		70 /* % */

/*
 * Htp is set to first hole in the hash table. It's a macro for speed.
 */
#define next_name_hole(htp, size, htable) \
{ \
	register struct name_hash_table *htbase = htable; \
	while(htp->name != 0) \
		if(--htp < htbase) \
			htp = &htbase[size - 1]; \
}

/*
 * Given a hash value for a string, a string and a string length,
 * add the string to the keyword hash table. It hash been determined
 * by the caller that this string is *not* in the keyword data base.
 */
static struct object 
add_new_name(htp, name_thing, length)
register struct name_hash_table *htp;
register char *name_thing;
register int length;
{
	/* Hash table related declarations */
 	static unsigned int hash_cnt = 0;	     /* No. non-null entries */
	register unsigned int size = name_hash_table_size;
	register int total_size;

	/* String table related declarations */
	static char *free_pos = (char *)0;    /* First free string location */
	static char *end_ptr = (char *)0;	/* End of string pool */
	register char *sptr = free_pos;		/* String table pointer */
	register unsigned int t;		/* a temporary */
	struct object ret;			/* Return object */

	assert(htp->name == 0);		/* paranoia */
	assert(htp >= name_hash_table
			&& htp < &name_hash_table[name_hash_table_size]);
	/*
	 * Determine the length of string. Allocated some space
	 * for it and copy the string into that space.
	 */
	
	/*
	 * See if the hash table has to be grown before adding new item.
	 */
	if (++hash_cnt > (size * HASH_TABLE_MAX_PERCENT) / 100) {
		t = (size * sizeof(struct name_hash_table)) / VIRTUAL_PAGESIZE;
		++t;		/* Growth in virtual pages */
		size = (t * VIRTUAL_PAGESIZE) / sizeof(struct name_hash_table);
#ifdef KEYWORD_MONITOR
		Printf("\thash table");
#endif
		name_hash_table = rehash(name_hash_table_size, name_hash_table,
				size, (struct name_hash_table *)pagemalloc(t));
		
		name_hash_table_size = size;
		/*
		 * Can't rely on htp if a rehash occurs, so 
		 * recurse, recalculating a new htp. 
		 * It's expensive, but should occur infrequently.
		 */
		return(new_name_from_buf(name_thing, length));
	}


	/*
	 * Space allocation for the keyword name length and string.
	 */
	total_size = ((((int)&((struct name_data *)0)->name[length])+3) & ~3);

	/*
	 * Might occasionally waste tail end of a name string block.
	 */
	if (sptr + total_size >= end_ptr) {
		t = (free_pos == (char *)0) ?
			PAGE_ROUNDUP(INITIAL_STRING_TABLE_SIZE) : 1;
#ifdef KEYWORD_MONITOR
		Printf("\tstring table");
#endif

		/* Allow names > allocator page size, but round up */
		if (total_size > VIRTUAL_PAGESIZE) 
		    t = PAGE_ROUNDUP(total_size);
		sptr = (char *)pagemalloc(t);
		MA_adjust(interpreter_family, name_overhead,
			  t *VIRTUAL_PAGESIZE);
		assert(((unsigned)sptr & 01) == 0);
		end_ptr = sptr + t * VIRTUAL_PAGESIZE;
	}

	/* Can't handle strings larger than this: */
	assert(length <= MAX_NAME_LEN);

	/*
	 * Set the free pointer to next allocatable position in the
	 * string table.
	 */
	free_pos = sptr + total_size;
	MA_create(interpreter_family, name_data, total_size);
	MA_adjust(interpreter_family, name_overhead, 0 - total_size);
	/*
	 * Add string length and string contents to the string table.
	 */
	{	
		/* 
		 * This assignment will cause a lint warning. It is assumed
		 * to be safe, however, as long as sptr is on a 1/2 word
		 * boundary which it should be by this point.
		 */
		register struct name_data *name = (struct name_data *)sptr; 
		name->namelen = length;
		xnewscopy(&name->name[0], name_thing, length);

		/* Compose a struct object for return */
		set_typed_entity_object(&ret, name_type, name);
	}

	/*
	 * Lint alignment warning, but should be ok as long as sptr
	 * refers to a an address on a 1/2 word boundary.
	 */
#ifdef FULLDEBUG	/* paranoia */
	assert((((unsigned)&(((struct name_data *)sptr)->name)) & 01) == 0);
	assert((((unsigned)&(((struct name_data *)sptr)->namelen)) & 01) == 0);
#endif
	htp->name = (struct name_data *)sptr;
	return(ret);			/* Return the object struct */
}

static struct name_hash_table *
rehash(oldsize, oldtable, newsize, newtable)
register unsigned oldsize;
register struct name_hash_table *oldtable;
register unsigned int newsize;
register struct name_hash_table *newtable;
{
	register struct name_hash_table *old, *newhtp;
	register unsigned hash;
	register char *name;
	register int len;

	/* zero the keyword name ptrs. zero signifies hash table hole  */
	memset((char *)newtable, 0, (int)newsize * sizeof(struct name_hash_table));
	MA_adjust(interpreter_family, name_hash,
		  (newsize - oldsize) * sizeof(struct name_hash_table));

 	old = oldtable;
	while(oldsize-- > 0) {
		if (old->name != 0) {
			hash = 0;
			len = old->name->namelen;
			name = old->name->name;
			hash_name(hash, len, name);
			newhtp = &newtable[hash % newsize];
			next_name_hole(newhtp, newsize, newtable);
			assert(newhtp->name == 0);
			assert(old->name != 0);
			*newhtp = *old;
		}
		++old;
	}
	pagefree((char *)oldtable);	/* Free oldtable page(s) */
	return(newtable);		/* Return pointer to new table */
}

/*
 * Lookup a keyword name in the keyword table. If found, return
 * the keyword object. If not found return a null object.
 * Makes no assumption about a null terminated name - length is important.
 * Never creates a keyword.
 */

struct object
get_name_from_buf(name, len)
    register char *name;
    register	len;
{
    register unsigned    hash = 0;
    register char *tn = name;
    register struct name_hash_table *htp;
    register rlen = len;
    struct object name_object;

    hash_name(hash, rlen, tn);
    htp = &name_hash_table[hash % name_hash_table_size];
    while(htp->name != 0) {
	if (htp->name->namelen == len) {
	    register char *s1 = htp->name->name;
	    rlen = len;
	    tn = name;
	    while(rlen >= 0) {
	    /*
	     * Following comparison should run as fast 
	     * or equal to a bcmp for many machines.
	     * True for sparc and 68020s.
	     */
	    if (!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++) {
		    if (rlen == -1) {
			set_name_object(&name_object, htp->name);
			return name_object;
		    }
		    else
			break;
		    }
		}
	    }
	if (--htp < name_hash_table)
	    htp = &name_hash_table[name_hash_table_size - 1];
    }
    assert(htp->name == 0);	/* sanity */
    clear_object(&name_object);
    assert(name_object.type == null_type);	/* Return value on failure */
    return name_object;
}

/*
 * See if name is in the keyword data base, if it isn't then
 * put name into the keyword data base and return a keyword object
 * which represents the "name" keyword.
 */
struct object
new_name_from_str(name)
    register char *name;
{
    register unsigned    hash = 0;
    register char *tn = name;
    register int c;
    register struct name_hash_table *htp;
    register int len;
    struct object name_object;

    c = *tn;
    while (c) {		/* Assumes a null-terminated string */
	hash = name_hash_generator(hash, c);	/* Calc hash value too */ 
        c = *++tn;
    }
    len = tn - name;

    htp = &name_hash_table[hash % name_hash_table_size];
    while(htp->name != 0) {
	if (htp->name->namelen == len) {
	    register char *s1 = htp->name->name;
	    register int rlen = len;
	    tn = name;
	    while(rlen >= 0) {
	    /*
	     * Following comparison should run as fast 
	     * or equal to a bcmp for many machines.
	     * True for sparc and 68020s.
	     */
	    if (!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++) {
		    if (rlen == -1) {
			set_name_object(&name_object, htp->name);
			return name_object;
		    }
		    else
			break;
		    }
		}
	    }
	if (--htp < name_hash_table)
	    htp = &name_hash_table[name_hash_table_size - 1];
    }
    return(add_new_name(htp, name, len));	/* Not found, create name */
}

struct object
new_name_from_buf(name, len)
    register char *name;
    register	len;
{
    register unsigned    hash = 0;
    register char *tn = name;
    register struct name_hash_table *htp;
    register rlen = len;
    struct object name_object;

    hash_name(hash, rlen, tn);
    htp = &name_hash_table[hash % name_hash_table_size];
    while(htp->name != 0) {
	if (htp->name->namelen == len) {
	    register char *s1 = htp->name->name;
	    rlen = len;
	    tn = name;
	    while(rlen >= 0) {
	    /*
	     * Following comparison should run as fast 
	     * or equal to a bcmp for many machines.
	     * True for sparc and 68020s.
	     */
	    if (!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++ ||
		!rlen-- || *s1++ != *tn++) {
		    if (rlen == -1) {
			set_name_object(&name_object, htp->name);
			return name_object;
		    }
		    else
			break;
		    }
		}
	    }
	if (--htp < name_hash_table)
	    htp = &name_hash_table[name_hash_table_size - 1];
    }
    return(add_new_name(htp, name, len));
}


char *
pagemalloc(npages)
unsigned npages;
{
	char *malloc();
#ifdef KEYWORD_MONITOR
	Printf(" allocation bytes=%d\n", npages * VIRTUAL_PAGESIZE);
#endif
	return(malloc((unsigned)(npages * VIRTUAL_PAGESIZE)));
}

initialize_0_keywords()
{
    register int size =
	PAGE_ROUNDUP(INITIAL_HASH_TABLE_SIZE * sizeof(struct name_hash_table)); 

#ifdef KEYWORD_MONITOR
    Printf("\thash table ");
#endif
    name_hash_table = (struct name_hash_table *)pagemalloc((unsigned)size);
    MA_create(interpreter_family, name_hash, size * VIRTUAL_PAGESIZE);
    memset((char *)name_hash_table, 0, size * VIRTUAL_PAGESIZE);
    name_hash_table_size =
		(size * VIRTUAL_PAGESIZE) / sizeof(struct name_hash_table);
    
}
