#ident "@(#)objects.c	24.34 92/02/06 LIBNUCLEUS SMI"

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

#include <palloc/memaccount.h>
extern unsigned core_family;

#include <fcntl.h>
#include <NeWS/PostScript.h>
#include <NeWS/visual.h>
#include <NeWS/debug.h>
#include <nucleus/debugdict.h>
#include <nucleus/compile.h>
#include <string.h>
#include <errno.h>

extern void make_async();
extern void open_socket();
extern void remove_selectable_inputfile();

/*
 * objects.c - General manipulation of PostScript data objects
 */


/*
 * Public
 */
Pool	*server_pool;		/* The pool for non-process allocations. */
REF	server_vm;		/* The vm object for server_pool. */

struct corpus *new_composite(/* *pool, *object, type,
				elements, initbytes */);

struct object open_file( /* fn, len, mode */ );
void        convert_string_to_name( /* o */ );
int         free_corpus( /* corpusp */ );	/* Free any corpus type */
int         free_visual_data( /* Visual_datap */);	/* Free visual_type container */

int count_accesses;

extern struct saveset *current_savelog;	/* The savelog attached to the
					 * current process, if it's in use */

struct object make_file_object();
/* ------------------------------------------------------------------------- */

/*
 * Given a pointer to the base of an unpacked array, create an array corpus
 * attempt to pack the array and return an object which references the
 * new array. Called exclusively from parse_file.h at the point of 
 * executable array creation. 
 */
struct object
make_executable_array(where, num_objects, pflag)
    register struct object *where;	/* Base of unpacked array */
    register int num_objects;   /* No. objects represented */
    register int pflag;
{
    register struct corpus *b;
    register struct object *arraybuf;
    char *op;
    struct object ret;
    REF	ref;
    int nbytes;

    /* REMIND: need an out of space test? */
    arraybuf = (struct object *)
		ALLOCATE_LOCAL(1 + num_objects * (sizeof(struct object) + 1));

    if (!(pflag && do_packing(where, arraybuf, num_objects, &nbytes)))
	nbytes = num_objects * sizeof(struct object); 

    ref = pnew(current_pool, (pflag) ? packedarray_type
						   : array_type,
			     (Uns32)(corpus_size(array) + nbytes));
    b = corpus_of(ref);
    b->corpus.array.objects = array_end(b);

    set_object_from_ref(&ret, ref);
    ret.value.subarray.length = b->corpus.array.size = num_objects;
    if (pflag) {
	op = (char *)arraybuf;
	set_packed_array_size(b, nbytes);
        set_access(&ret, readonly_access);
    }
    else {
	op = (char *)where;
	unset_packed_array_flag(b);
    }
    xnewscopy((char *)b->corpus.array.objects, op, nbytes);

    DEALLOCATE_LOCAL((char *)arraybuf);
    return ret;
}


/*
 * Create any type of data storage object and return a REF pointing
 * to it.  Storage is zeroed or copied from the 'initbytes' arg.
 * If a pointer to an object is passed in, a struct object which
 * points at the new data object is initialized.
 */
struct corpus *
new_composite(pool, object, type, numelements, initbytes)
    Pool		*pool;
    struct object	*object;
    enum type		 type;
    register int	 numelements;
    char		*initbytes;
{
    REF				 ret;
    register struct corpus	*p;
    register int		 data_size;
    register char		*data_loc;

    assert(numelements >= 0);
    switch (type) {
    case dictionary_type: {
	register    init_size;
	DICT *d;
	Pool *datapool;
	/*
	 * each dict element is a key-value pair, so we need two objects for
	 * each element
	 */

	ret = pnew(pool, dictionary_type, 0);
	if (!(d = dict_of(ret)))
	    return (struct corpus *)NULL;

	if (numelements > CONVERT_TO_GROWABLE_DICT) {
	    init_size = system_dictionary == 0 ?
			INITIAL_SYSTEMDICT_SIZE : INITIAL_GROWABLE_SIZE;
	} else {
	    init_size = numelements;
	}
	numelements += 1;		/* Always pad the dict */

	datapool = pool;
	d->objects.refdict = (struct refdict *) palloc(datapool,
		     init_size * sizeof(struct refdict));
	MA_adjust(core_family, dictionary_type,
		(unsigned)(init_size * sizeof(struct refdict)));
	memset((char *)d->objects.refdict, 0, init_size*sizeof(struct refdict));

	d->max_size = (numelements - 1);
	d->size	= init_size;
	d->used	= 0;
	d->handler = FirstDictHandler;
	DICT_TRACE_REPORT(0, d, 0);
	DICT_STAT_REPORT(ds_create_type, d, 0);
	p = (struct corpus *) d;
	break;
    }
    CaseStringType:
	data_size = numelements * sizeof(unsigned char);
        ret = pnew(pool, string_type, (Uns32)&(((struct corpus *)0)->corpus.string.chars[numelements]));
        if (!(p = corpus_of(ret)))
	    return (struct corpus *)NULL;
	data_loc = (char *)p->corpus.string.chars;
	p->corpus.string.size = numelements;
	break;
    CasePackedarrayType:
	/* Silly assert to break debug server */
	assert(!is_packedarray_type(type));
    CaseArrayType:
	data_size = numelements * sizeof(struct object);
        ret = pnew(pool, array_type, (Uns32)(corpus_size(array) + data_size));
        if (!(p = corpus_of(ret)))
	    return (struct corpus *)NULL;
	data_loc = (char *)(p->corpus.array.objects = array_end(p));
	p->corpus.array.size = numelements;
	unset_packed_array_flag(p);
	break;
    default:
	 assert(0);
    }

    if (object) {
	set_object_from_ref(object, ret);
	if (type != dictionary_type)
	    object->value.substring.length = numelements;
    }

    if (initbytes) {
	assert(!(type == dictionary_type));	/* If this changes, then
						 * 2*numelements */
	xnewscopy(data_loc, initbytes, data_size);
    }

    return p;
}


/*
 * This is the restricted version of the file operator.
 * Since this is going in late I have modified as little
 * code as possible in order to avoid introducing bugs.
 */
struct object
restricted_open_file(fn, len, mode, err_str)
    char           *fn;
    int		    len;
    char	   *mode;
    char          **err_str;
{
    struct object   ret;
    register struct corpus *c = 0;
    PSFILE         *f = 0;
    PSFILE         *inf = 0;
    int		   close_on_exec_flag = 0;	/* make_file_object already sets this */
    char            fnb[256];

    errno = 0;
    /* Do a sanity check on access mode */
    if (mode[0] == '\0' || mode[1] != '\0') {
	if (err_str)
	    *err_str = NULL;
	ret.type = null_type;
	return ret;
    }
    if (len >= sizeof fnb)
	len = sizeof fnb - 1;
    strncpy(fnb, fn, len);
    fnb[len] = 0;

    if (fnb[0] != '%') {
	char            canonical[1024];

	if (mode[0] == 'r') {
	    if (abspath(fnb, canonical) < 0)
		inf = psio_open(fnb, "r");
	    else
		inf = psio_open(canonical, "r");
	}
    } else if (strcmp(fnb, "%stdin") == 0)
	c = stdin_file;
    else if (strcmp(fnb, "%stdout") == 0)
	c = stdout_file;
    else if (strcmp(fnb, "%stderr") == 0)
	c = stderr_file;

    if (f == 0 && inf == 0 && c == 0)
	clear_object(&ret);
    else {
	if (c == 0) {
	    ret = make_file_object(f, inf, len, fnb);
	    close_on_exec_flag = 1;
	} else {
	    set_typed_entity_object(&ret, file_type, c);
	    object_incref(&ret);
	}
    }
    if (inf) {
        if (!psio_dnimode(inf) && (strncmp(fnb, "/dev/dni", 8)) && strncmp(fnb, "/dev/nsp", 8))
	        make_async(psio_fileno(inf));
	if (!close_on_exec_flag && (psio_fileno(inf) > 2))
	    fcntl(psio_fileno(inf), F_SETFD, 1);
    }
    if (f) {
        if (!psio_dnimode(f) && (strncmp(fnb, "/dev/dni", 8)) && strncmp(fnb, "/dev/nsp", 8))
	        make_async(psio_fileno(f));
	if (!close_on_exec_flag && (psio_fileno(f) > 2))
	    fcntl(psio_fileno(f), F_SETFD, 1);
    }

    /*
     * I've moved this code here from an even more
     * improbable location (ps_file.c).
     */
    if (err_str) {
        extern char    *sys_errlist[];
        extern int      sys_nerr;
 
        if (errno > 0 && errno < sys_nerr) {
            *err_str = sys_errlist[errno];
        } else {
            *err_str = 0;
        }
    }

    return ret;
}

struct object
open_file(fn, len, mode, err_str)
    char           *fn;
    int		    len;
    char	   *mode;
    char          **err_str;
{
    struct object   ret;
    register struct corpus *c = 0;
    PSFILE         *f = 0;
    PSFILE         *inf = 0;
    char            fnb[256];
    int		   close_on_exec_flag = 0;	/* make_file_object already sets this */

    errno = 0;
    /* Do a sanity check on access mode */
    if (mode[0] == '\0' || mode[1] != '\0') {
	if (err_str)
	    *err_str = NULL;
	ret.type = null_type;
	return ret;
    }
    if (len >= sizeof fnb)
	len = sizeof fnb - 1;
    strncpy(fnb, fn, len);
    fnb[len] = 0;
    if (fnb[0] != '%') {
	char            canonical[256];

	if (mode[0] == 'r') {
	    if (abspath(fnb, canonical) < 0)
		inf = psio_open(fnb, "r");
	    else
		inf = psio_open(canonical, "r");
	} else {		/* writing */
	    if (abspath(fnb, canonical) < 0)
		f = psio_open(fnb, mode);
	    else
		f = psio_open(canonical, mode);
	}
    } else if (strcmp(fnb, "%stdin") == 0)
	c = stdin_file;
    else if (strcmp(fnb, "%stdout") == 0)
	c = stdout_file;
    else if (strcmp(fnb, "%stderr") == 0)
	c = stderr_file;
    else if (strncmp(fnb, "%socket", 7) == 0)
	open_socket(fnb + 7, &inf, &f);
    if (f == 0 && inf == 0 && c == 0)
	clear_object(&ret);
    else {
	if (c == 0) {
	    ret = make_file_object(f, inf, len, fnb);
	    close_on_exec_flag = 1;
	} else {
	    set_typed_entity_object(&ret, file_type, c);
	    object_incref(&ret);
	}
    }
    if (inf) {
        if (!psio_dnimode(inf) && (strncmp(fnb, "/dev/dni", 8)))
	        make_async(psio_fileno(inf));
	if (!close_on_exec_flag && (psio_fileno(inf) > 2))
	    fcntl(psio_fileno(inf), F_SETFD, 1);
    }
    if (f) {
        if (!psio_dnimode(f) && (strncmp(fnb, "/dev/dni", 8)))
	        make_async(psio_fileno(f));
	if (!close_on_exec_flag && (psio_fileno(f) > 2))
	    fcntl(psio_fileno(f), F_SETFD, 1);
    }

    /*
     * I've moved this code here from an even more
     * improbable location (ps_file.c).
     */
    if (err_str) {
        extern char    *sys_errlist[];
        extern int      sys_nerr;
 
        if (errno > 0 && errno < sys_nerr) {
            *err_str = sys_errlist[errno];
        } else {
            *err_str = 0;
        }
    }

    return ret;
}


struct object
make_file_object(f, inf, len, fnb)
    PSFILE *f, *inf;
    char *fnb;
{
    register struct corpus *c;
    struct object ret;
    REF ptmp;

    ptmp = pnew(current_pool, file_type, 0);
    set_object_from_ref(&ret, ptmp);
    c = corpus_of(getref(&ret));
    /* BUG FIXED:  make_file_object did not check for VMerror */
    if (new_composite(current_pool, &c->corpus.file.fname,
	    string_type, len, fnb) == NULL) {
	ret.type = null_type;
	return ret;
    }
    clear_object(&(c->corpus.file.xstr));
    c->corpus.file.inbuf = c->corpus.file.outbuf = 0;
    if (f) {
	if (psio_fileno(f) > 2)
	    fcntl(psio_fileno(f), F_SETFD, 1);
	if (psio_fileno(f) >= maximum_fd)
	    maximum_fd = psio_fileno(f) + 1;
	c->corpus.file.outbuf = f;
    }
    if (inf) {
	if (psio_fileno(inf) > 2)
	    fcntl(psio_fileno(inf), F_SETFD, 1);
	if (psio_fileno(inf) >= maximum_fd)
	    maximum_fd = psio_fileno(inf) + 1;
	c->corpus.file.inbuf = inf;
    }
    c->corpus.file.tok = 0;
    c->corpus.file.ntok = 0;
    return ret;
}


void
convert_string_to_name(o)
    register struct object *o;
{
    struct object name_object;

    if (!is_string_type(o->type))
	return;
    name_object =
        new_name_from_buf((char *)corpus_of(*o)->corpus.string.chars +
		o->value.substring.start,
		(int)o->value.substring.length);
    object_decref(o);
    *o = name_object;	/* Return value */
}

void
convert_string_to_existing_name(o)
    register struct object *o;
{
    struct object name_object;

    if (!is_string_type(o->type))
	return;
    name_object = get_name_from_buf((char *)corpus_of(*o)->corpus.string.chars +
		o->value.substring.start, (int) o->value.substring.length);
    if (name_object.type != null_type) {
	object_decref(o);
	*o = name_object;	/* Found, go ahead and do assignment */
    }
}

/*
 * Free a corpus data structure and associated information.
 * This function is invoked automatically from call_destroy_proc()
 * when a refcount becomes zero.  Note that any existing instance
 * dictionary is cleaned up in call_destroy_proc(), so we don't even
 * check for an instancedict here.
 */
int
free_corpus(ref)
    REF ref;
{
    register struct corpus *p = corpus_of(ref);

    assert(p->refcount == 0);

#ifdef DEBUG
    if (verbose /* && p->type != event_type */ ) {
	struct object o;
	set_typed_entity_object(&o, p->type, (ENTITY *)p);
	psio_fprintf(psio_stdout, "Freed ");
	switch (p->type) {
	CasePackedarrayType:
	CaseArrayType:
	    o.value.substring.length = p->corpus.array.size;
	CaseStringType:
	    o.value.substring.length = p->corpus.string.size;
	    break;
	}
	decode_object(psio_stdout, o, 1);
	psio_putc('\n', psio_stdout);
    }
#endif

    switch (p->type) {
    CaseStringType:
	if (p->corpus.string.size > sizeof(p->corpus.string.chars))
	    MA_adjust(core_family, string_type,
		      (unsigned)(corpus_size(string)-
				 (int)(&(((struct corpus *)0)->corpus.string
					 .chars[p->corpus.string.size]))));
	break;
    CasePackedarrayType:
    CaseArrayType:
	assert(p->corpus.array.interest_backptr == 0);
        {
            struct object temp;
            set_object_from_ref(&temp, ref);
            clear_array_breakpoint(&temp);
        }
        {
            register int n;
	    register struct object *optr = p->corpus.array.objects;
	    if (ispacked_array_corpus(p)) {
		register unsigned char *cop = (unsigned char *)optr;
		struct object o;

try_again:
                switch (*cop++) {
		case packed_terminator:
		    MA_adjust(core_family, packedarray_type,
			      (unsigned)(0-(cop - (unsigned char *)optr)));
		    goto done;
                case packed_executable_name:
                case packed_name:
                    cop += sizeof_packed_addr;
                    goto try_again;
                case unpacked_object:
		    unpack_object(&o, cop);
                    object_decref(&o);
                    cop += sizeof_packed_object;
                    goto try_again;
                }
		goto try_again;

            } else {
	        n = p->corpus.array.size;
		MA_adjust(core_family, p->type,
			  (unsigned)(0-(n * sizeof(struct object))));
		while(--n >= 0) {
		    object_decref(optr);
		    ++optr;
		}
	    }
	    if (p->corpus.array.objects != array_end(p))
		pfree(p->corpus.array.objects);
        }
        break;
    CaseFileType: {
	register ifd = -1, ofd = -1;
	register PSFILE *infile = 0, *outfile = 0;
	register eexec_file = is_file_type(p->corpus.file.xstr.type);

	if (corpus_of(p->corpus.file.fname))
	    object_decref(&p->corpus.file.fname);
	if (corpus_of(p->corpus.file.xstr))
	    object_decref(&p->corpus.file.xstr);

	if (p->corpus.file.tok) {
	    register struct object *tokp;
	    for (tokp = &p->corpus.file.tok[p->corpus.file.ntok];
		 --tokp >= p->corpus.file.tok; ) {
		     object_decref(tokp);
		 }
	    pfree((char *)p->corpus.file.tok);
	}

	/*
	 * An eexec file object doesn't "own" the inbuf and outbuf structures.
	 */
	if (eexec_file)
	    break;

	if (p->corpus.file.outbuf) {
	    ofd = psio_fileno(p->corpus.file.outbuf);
	    if (ofd > 2 || ofd < 0 || psio_isstringfile(p->corpus.file.outbuf))
		outfile = p->corpus.file.outbuf;
	}
	if (p->corpus.file.inbuf) {
	    ifd = psio_fileno(p->corpus.file.inbuf);
	    if (ifd > 2 || ifd < 0 || psio_isstringfile(p->corpus.file.inbuf))
		infile = p->corpus.file.inbuf;
	}
	/*
	 * psio_close handles a zero pointer sanely.
	 */
	psio_close(outfile);
	if (infile && ifd == ofd)
	    psio_fileno(infile) = -1;	/* Saves an unnecessary close(2) */
	psio_close(infile);
	/*
	 * remove_selectable_file handles a -1 fd sanely.
	 */
	remove_selectable_inputfile(ifd);
	remove_selectable_outputfile(ofd);

	break;
	}
    case event_type:
	event_dec_refs(&ref);
	break;
    case monitor_type:
	assert(p->corpus.monitor.holder == 0);
	break;
    case shape_type:
	cs_destroyshape(p->corpus.shape);
	break;
    case opaque_type:
	/* NOOP */
	break;
    case vm_type: {
	register Pool	*pool = p->corpus.vm.vm_pool;

	object_decref(&p->corpus.vm.vm_name);
	/* free pool object before discarding pool pages */
	pfree(p);
	discard_pool(pool);
	return(0);
    }
    default:		/* shouldn't happen */
	assert(0);
    }
done:
    pfree(p);
    return(0);
}

/*
 * Free the container object for a visual_type reference.
 */
int
free_visual_data(ref)
    REF ref;
{
    register Visual_datap vdp = visual_of(ref);

    pfree(vdp);
    return(0);
}


/*
 * Increase the size of a growable by 'size' elements. The new space is
 * uninitialized. Returns 1 for success, 0 for failure.
 */
int
extend_growable(gb, size)
    register struct corpus *gb;
    int         size;
{
    if (size >= 1 << 16)
	return 0;
    switch (gb->type) {
    CasePackedarrayType:
	assert(ispacked_array_corpus(gb) == 0);
	break;
    CaseArrayType:
	{
            register char	*o, *corpus_end;
	    register unsigned	new_bytes, old_bytes;
            o = (char *) gb->corpus.array.objects;
	    corpus_end = (char *) array_end(gb);
	    new_bytes  = size * sizeof(struct object);
	    old_bytes  = gb->corpus.array.size * sizeof(struct object);
	    if (o == corpus_end) {
		if (new_bytes < old_bytes) {
		    o = (char *) prealloc(gb, corpus_size(array) + new_bytes);
		    assert(o == ((char *)gb));
		} else {
		    gb->corpus.array.objects =
			(struct object *) palloc(pool_of(o), new_bytes);
		    xnewscopy((char *)gb->corpus.array.objects, o, (int)old_bytes);
		    o = (char *) prealloc(gb, corpus_size(array));
		    assert(o == ((char *)gb));
		}
	    } else {
		gb->corpus.array.objects =
		    (struct object *) prealloc(o, new_bytes);
	    }
	    if (new_bytes > old_bytes)
		memset(((char *)gb->corpus.array.objects) + old_bytes, 0,
		      (int)(new_bytes - old_bytes));
	    MA_adjust(core_family, array_type, new_bytes - old_bytes);
	    gb->corpus.array.size = size;
	}
	break;
    case dictionary_type: {
	DICT *dict;

	dict = (DICT *) gb;
	size <<= 1;
	if ((int)dict->max_size > size)
	    return 0;
	dict->max_size = size;
	break;
	}
    }
    return 1;			/* Success */
}





/*
 * Doesn't change the type of the corpus to array type,
 * just tranforms the array objects from compressed to full width
 * objects. For practical purposes, it's still a packed array. 
 */
struct object *
unpack(b, keep_old_array)
    register struct corpus *b;
    register int keep_old_array;
{
    register unsigned char *packedobject; 
    register int len;
    register struct object *newbase;
    register struct object *obj;
    unpacked_addr addr;

    assert(is_packedarray_type(b->type));

    packedobject = (unsigned char *)b->corpus.array.objects;
    len = b->corpus.array.size * sizeof(struct object);
    newbase = (struct object *) palloc(pool_of(packedobject), len);
    obj = newbase;

    while (TRUE) {

try_again:

	switch (*packedobject) {
	case packed_terminator:
	    goto done;
	case packed_executable_name:
            unpack_addr(&addr, &packedobject[1]);
            set_executable_name_from_address(obj, addr);
            packedobject += (1 + sizeof_packed_addr);
            break;
	case packed_name:
            unpack_addr(&addr, &packedobject[1]);
            set_name_from_address(obj, addr);
            packedobject += (1 + sizeof_packed_addr);
            break;
	case unpacked_object:
	    unpack_object(obj, &packedobject[1]);
            packedobject += (1 + sizeof_packed_object);
            break;
	default:
	    if (unpacked_objects[*packedobject].type == maximum_type) {
		packedobject++;
	        goto try_again;
	    }
            *obj = unpacked_objects[*packedobject];
	    packedobject++;
	    break;
	}

        ++obj;
    }

done:

    obj = (struct object *) NULL;
    if (keep_old_array) {
        obj = b->corpus.array.objects;
    } else {
	/* the change will be permanent, account for it */
	MA_adjust(core_family, packedarray_type,
		  (unsigned) ((b->corpus.array.size * sizeof(struct object))
			      - b->corpus.array.packed_size));
	if (b->corpus.array.objects == array_end(b))
	    prealloc(b, corpus_size(array));
	else
	    pfree(b->corpus.array.objects);	/* Free old object array */
    }
    b->corpus.array.objects = newbase;		/* Plug in new object array */
    /* Size field of unpacked array is always No. of elements */
    unset_packed_array_flag(b);			/* Indicate unpacked array */
    return obj;
}

struct object
get_packedarray_interval(array, i, cnt)
register struct object *array;
register int i, cnt;
{
    register struct corpus *cp = corpus_of(*array);
    register int executable = array->executable;
    register struct object *old;
    register int packed_size;
    struct object new;

    /* Unpack packedarray and save old bits */
    packed_size = cp->corpus.array.packed_size;
    old = unpack(cp, TRUE);

    /* Intervals of packedarrays are (different) packedarrays */
    new = make_executable_array(&cp->corpus.array.objects[i], cnt, 1);
    new.executable = executable;	/* Restore old executability */

    /* Incref the copied objects */
    for (; cnt > 0; ++i, --cnt) {
	object_incref(&cp->corpus.array.objects[i]);
    }

    /* Restore old bits */
    pfree(cp->corpus.array.objects);
    cp->corpus.array.objects = old;
    set_packed_array_size(cp, packed_size);

    return (new);
}

struct object
get_packedarray_object(array, i)
register struct object *array;
register int i;
{
    register struct corpus *cp = corpus_of(*array);
    register struct object *old;
    register int packed_size;
    struct object ret;

    /* Unpack packedarray and save old bits */
    packed_size = cp->corpus.array.packed_size;
    old = unpack(cp, TRUE);

    /* Get object */
    ret = cp->corpus.array.objects[i];

    /* Restore old bits */
    pfree(cp->corpus.array.objects);
    cp->corpus.array.objects = old;
    set_packed_array_size(cp, packed_size);

    return (ret);
}


/* 
 * ip is the current packedarray execution pointer, base
 * is the base of the array (i.e. cp->corpus.array.objects.
 */

int
get_packedarray_index(ip, base)
    register unsigned char *ip;
    register unsigned char *base;
{
    register int index = 0;
    if (ip < base) {
        assert(FALSE);
        return -1;
    }
    while (ip > base) {
	switch (*base) {
	case packed_terminator:
            assert(FALSE);
	    return -1;
	case packed_executable_name:
	case packed_name:
	    base += (1 + sizeof_packed_addr);
	    break;
	case unpacked_object:
	    base += (1 + sizeof_packed_object);
	    break;
	default:
	    if (unpacked_objects[*base].type == maximum_type) {
		base++;
		continue;
            }
            base++;
	    break;
        }
	++index;
    }
    assert(ip == base);
    return index;
}


void
initialize_objects()
{
    extern char *getenv();
    extern char srvr_pool_name[];
    REF ptmp;

    server_vm = pnew(server_pool, vm_type, 0);
    corpus_of(server_vm)->corpus.vm.vm_pool = server_pool;
    new_composite(server_pool, &corpus_of(server_vm)->corpus.vm.vm_name,
		  string_type, strlen(srvr_pool_name), srvr_pool_name);
    current_vm = server_vm;
    ptmp = pnew(server_pool, file_type, 0);
    stdout_file = corpus_of(ptmp);
    new_composite(server_pool, &stdout_file->corpus.file.fname,
		  string_type, 7, "%stdout");
    stdout_file->corpus.file.outbuf = psio_stdout;
    stdout_file->corpus.file.inbuf = 0;
    stdout_file->corpus.file.tok = 0;
    stdout_file->corpus.file.ntok = 0;

    ptmp = pnew(server_pool, file_type, 0);
    stderr_file = corpus_of(ptmp);
    new_composite(server_pool, &stderr_file->corpus.file.fname,
		  string_type, 7, "%stderr");
    stderr_file->corpus.file.outbuf = psio_stderr;
    stderr_file->corpus.file.inbuf = 0;
    stderr_file->corpus.file.tok = 0;
    stderr_file->corpus.file.ntok = 0;

    ptmp = pnew(server_pool, file_type, 0);
    stdin_file = corpus_of(ptmp);
    new_composite(server_pool, &stdin_file->corpus.file.fname,
		  string_type, 6, "%stdin");
    stdin_file->corpus.file.outbuf = 0;
    stdin_file->corpus.file.inbuf = psio_stdin;
    stdin_file->corpus.file.tok = 0;
    stdin_file->corpus.file.ntok = 0;

    psio_setnonblock(psio_stdin);
    psio_setnonblock(psio_stdout);
    psio_setnonblock(psio_stderr);

}
