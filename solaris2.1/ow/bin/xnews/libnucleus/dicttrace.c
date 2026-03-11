#ident "@(#)dicttrace.c	24.8 92/01/27 LIBNUCLEUS SMI"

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

#include <sys/types.h>
#include <ctype.h>
#include <sys/file.h>
#include <math.h>

#include <NeWS/PostScript.h>

#if !(defined(SYSV) && !defined(sun))
#include <alloca.h>			/* REMIND: sunos dependency */
#endif

/*
 *	Dictionary activity tracing and statistics code.
 */

#ifdef	DICT_TRACE

/*
 * Private
 */
int dict_trace_fd = -1;
int dict_stats_fd = -1;
int dict_trace_flg;
int dict_stats_flg;


/* ------------------------------------------------------------------------ */

/*
 * Tell the user about a magic-dict operation.
 */
report_magic_dict_operation(k, v, ro)
    struct object k, v;
    struct corpus *ro;
{
    struct object o;

    psio_fprintf(psio_stderr,"\t+key=");
    decode_object(psio_stderr, k, 4);

    psio_fprintf(psio_stderr,"\n\t+value=");
    decode_object(psio_stderr, v, 4);

    set_typed_entity_object(&o, ro->type, ro);
    psio_fprintf(psio_stderr,"\n\t+data_object=");
    decode_object(psio_stderr, o, 4);
    psio_fprintf(psio_stderr,"\n");
    psio_flush(psio_stderr);
}

/* Print stats on keywords */
#ifdef TI_UNCOMPLETED_WORK
keywordstats(ee)
    register struct execution_environment *ee;
{
    register int i, strlength = 0,  nkeywords = 0;
    register struct object *optop = ee->optop;
    register struct name_data *htp;

    for(i=0; i < kwd_hash_table_size; i++) {
        if ((htp = kwd_hash_table[i].kwd) != 0) {
	    strlength += htp->namelen;
	    ++nkeywords;
        }
    }
    set_integer_object(optop + 0, nkeywords);
    set_integer_object(optop + 1, strlength);
    ee->optop += 2;
}
#endif /* TI_UNCOMPLETED_WORK */

static char *
get_strval(obj)
struct object obj;
{
	register struct corpus *c = corpus_of(obj);
	register unsigned char *p;
	register int len = obj.value.substring.length;
	static char buf[256];
	p = c->corpus.string.chars + obj.value.substring.start;
	xnewscopy(buf, p, len);
	buf[len] = '\0';
	return(buf);
}

/* trace dictionary creation, growth and destruction */
#ifdef TI_UNCOMPLETED_WORK
static
dict_trace(ee)
    register struct execution_environment *ee;
{

    register char *p;

    if (!is_string_type(ee->optop[-1].type)) {
	ee->error_code = typecheck_error_code;
	return;
    }

    p = get_strval(ee->optop[-1]);

    if(strcmp(p, "+on") == 0) {
	if(dict_trace_fd < 0)
		goto badfile;
	dict_trace_flg = 1;
    }
    else if(strcmp(p, "+off") == 0)
	dict_trace_flg = 0;
    else if(strcmp(p, "+label") == 0) {
	if(dict_trace_fd < 0)
	    goto badfile;
	write(dict_trace_fd,
	      "activity   addr     size used maxs maxu\n", 40);
    }
    else if (*p == '+')		/* don't allow files names starting with + */
	goto badfile;
    else {
	if(dict_trace_fd >= 0)
		close(dict_trace_fd);
	if((dict_trace_fd = open(p, O_WRONLY|O_CREAT|O_TRUNC, 0644)) < 0)
	    goto badfile;
	dict_trace_flg = 1;
    }
    ee->optop--;
    return;
badfile:
    ee->error_code = invalidfileaccess_error_code;
    return;
}
#endif /* TI_UNCOMPLETED_WORK */

dict_trace_report(old, new, shrunk)
register struct corpus *old, *new, *shrunk;
{
    char buf[256];

    if (old->type != dictionary_type)
        return;
    if (new->type != dictionary_type)
        return;
    if (shrunk->type != dictionary_type)
        return;
    if (shrunk != 0) {
	sprintf(buf,"%-10s %8x %4d %4d %4d %4d\n",
			"shrunkdict", shrunk,
			shrunk->corpus.dictionary.size,
			shrunk->corpus.dictionary.used,
			shrunk->corpus.dictionary.max_size,
			shrunk->corpus.dictionary.max_use);
    }
    else if (old == 0) {
	sprintf(buf, "%-10s %8x %4d %4d %4d %4d\n",
			"newdict", new,
			new->corpus.dictionary.size,
			new->corpus.dictionary.used,
			new->corpus.dictionary.max_size,
			new->corpus.dictionary.max_use);
    }
    else if (new == 0) {
	sprintf(buf, "%-10s %8x %4d %4d %4d %4d\n",
			"freedict", old,
			old->corpus.dictionary.size,
			old->corpus.dictionary.used,
			old->corpus.dictionary.max_size,
			old->corpus.dictionary.max_use);
    }
    else {
	sprintf(buf, "%-10s %8x %4d %4d %4d %4d => %4d %4d %4d %4d\n",
			"grwdict", old,
			old->corpus.dictionary.size,
			old->corpus.dictionary.used,
			old->corpus.dictionary.max_size,
			old->corpus.dictionary.max_use,
			new->corpus.dictionary.size,
			new->corpus.dictionary.used,
			new->corpus.dictionary.max_size,
			new->corpus.dictionary.max_use);
    }
    write(dict_trace_fd, buf, strlen(buf));
}

static int accession;
static struct corpus *trace_bod = 0;
#ifdef TI_UNCOMPLETED_WORK
static
dict_stats(ee)
    register struct execution_environment *ee;
{

    register char *p;

    if (!is_string_type(ee->optop[-1].type)) {
	ee->error_code = typecheck_error_code;
	return;
    }

    p = get_strval(ee->optop[-1]);
    if (strcmp(p, "+off") == 0)
	dict_stats_flg = 0;
    else if(strcmp(p, "+on") == 0) {
	if(dict_stats_flg < 0)
		goto badfile;
	dict_stats_flg = 1;
    }
    else if(strncmp(p, "+trace", 6) == 0) {
	p = &p[6];
	while(isspace(*p))
	    ++p;
	if (isdigit(*p)) {
	    if(*p == '0')
		++p;
	    if(*p == 'x' || *p == 'X')
		++p;
	    sscanf(p, "%x", &trace_bod); /* (+trace 0) shuts off tracing */
	}
	else if(strncmp(p, "system_dict", 12) == 0)
	    trace_bod = system_dictionary;
    }
    else if(strncmp(p, "+sum", 4) == 0)
	print_summary();
    else if(strcmp(p, "+label") == 0) {
	if(dict_stats_fd < 0)
		goto badfile;
	print_stats(0);
    }
    else if(*p == '+')		/* don't allow filename starting with + */
	goto badfile;
    else {
	if(accession > 0)
		dict_stats_report(ds_print_type, 0, 0);
	clear_stats();
	if(dict_stats_fd >= 0)
	    close(dict_stats_fd);
	if((dict_stats_fd = open(p, O_WRONLY|O_CREAT|O_TRUNC, 0644)) < 0)
		goto badfile;
	dict_stats_flg = 1;
    }
    ee->optop--;
    object_decref(ee->optop);
    return;
badfile:
    ee->error_code = invalidfileaccess_error_code;
    return;
}
#endif /* TI_UNCOMPLETED_WORK */

#define STATSIZ 2003	/* should be a prime? */
#define MAXCOLLISION 6	/* not robust, if changed look for changes below */

static
struct dict_stat {
    struct corpus *addr;		/* address of dict */
    unsigned short size;		/* corpus.dict.size */
    unsigned short used;		/* corpus.dict.used */
    unsigned short collision[MAXCOLLISION];	/* c[0]==direct hit */
    unsigned short accession;		/* creation order */
    enum dict_stat_type type;
} dict_stat[STATSIZ];
static int totcollisions, collisions[MAXCOLLISION];

dict_stats_report(t, db, val)
    register enum dict_stat_type t;
    register struct corpus *db;
    register int val;
{
    register int i, hval;
    register struct dict_stat *s;
    register struct corpus *tbod = trace_bod;

    if (db->type != dictionary_type)
	return;
    if(db != 0) {
	i = hval = (unsigned int)db % STATSIZ;	/* hash on dict address */
	while (1) {
	    s = &dict_stat[hval];
	    if(s->addr == 0) {
		if(tbod != db && t != ds_create_type)
		    return; /* only service dicts in stats window or tracebod */
		s->addr = db;
		s->size = db->corpus.dictionary.size;
		s->used = db->corpus.dictionary.used;
		s->accession = ++accession;
		if(db == system_dictionary)
		    s->type = ds_systemdict_type;
		else
		    s->type = ds_active_type;
		break;
	    }
	    if(s->addr == db && s->type != ds_free_type) {
		if (s->size != db->corpus.dictionary.size
				|| s->used != db->corpus.dictionary.used) {
		    print_stats(s);			/* flush old data */
		    s->size = db->corpus.dictionary.size;/* reassign fields */
		    s->used = db->corpus.dictionary.used;
		    for(i=0; i < MAXCOLLISION; ++i) {
			collisions[i] += s->collision[i]; /* save colls */
			s->collision[i] = 0;
		    }
		}
		break;
	    }
	    if(++hval >= STATSIZ)
		hval = 0;
	    if(hval == i) {
		psio_fprintf(psio_stderr,"PANIC:dictstat table full\n");
		psio_flush(psio_stderr);
		break;
	    }
	}
    }
    switch(t) {
    case ds_print_type:
	for(i=0; i < STATSIZ; i++)
	    if(dict_stat[i].addr)
		print_stats(&dict_stat[i]);
	break;
    case ds_collide_type:
	--val;			/* always one too big */
	totcollisions += val;	/* the zero values will have no effect */
	if(val >= MAXCOLLISION)
	    val = MAXCOLLISION - 1;
	s->collision[val]++;
	break;
    case ds_free_type:
	s->type = ds_free_type;
	break;
    }
}

clear_stats()
{
    register int i;
    if(accession == 0)
	return;
    for(i=0; i < MAXCOLLISION; ++i)
	collisions[i] = 0;
    totcollisions = accession = 0;
    memset((char *) dict_stat, 0, sizeof(struct dict_stat) * STATSIZ);
}

/* Traverse hash table and gather some global stats */
print_summary()
{
    register int nfree, nactive, nused, totslots, i, j;
    register struct dict_stat *s;
    int t[MAXCOLLISION];

    nfree = nactive = nused = totslots = 0;

    for(i=0; i < MAXCOLLISION; i++)
	t[i] = 0;
    for (i=0; i < STATSIZ; ++i) {
	s = &dict_stat[i];
	if (s->addr == (struct corpus *)0)
		continue;
	if (s->type == ds_free_type) {
	    ++nfree;
	    continue;
	}
	if (s->type != ds_active_type && s->type != ds_systemdict_type) {		/* sanity clause */
	    psio_fprintf(psio_stderr,"PANIC:dict_stats unknown type\n");
	    psio_flush(psio_stderr);
	}
	++nactive;
	totslots += s->addr->corpus.dictionary.size;
	nused += s->addr->corpus.dictionary.used;
	for(j=0; j < MAXCOLLISION; ++j)
		t[j] = collisions[j] + s->collision[j];
    }
    psio_fprintf(psio_stdout,"Dict Stats For Current Window:\n");
    psio_fprintf(psio_stdout,"Number created = %d\n", accession);
    psio_fprintf(psio_stdout,"Number active = %d\n", nactive);
    psio_fprintf(psio_stdout,"Number freed = %d\n", nfree);
    psio_fprintf(psio_stdout,"Object Slot Statistics for Active Dicts:\n");
    psio_fprintf(psio_stdout,"\tNumber of used slots =  %6d\n", nused);
    psio_fprintf(psio_stdout,"\tNumber of empty slots = %6d\n", totslots-nused);
    psio_fprintf(psio_stdout,"\tTotal Number of slots = %6d\n", totslots);
    psio_fprintf(psio_stdout,"Hash Information for all Created Dicts\nHits are for dicts in which the key was found\nTry #1 means key was found on 1st probe:\n");
    for (i=0; i < MAXCOLLISION - 1; ++i)
	psio_fprintf(psio_stdout,"\tHits on try #%d = %6d\n",
						i+1, t[i]);
    psio_fprintf(psio_stdout,"\tHits >=%d tries = %6d\n",
			MAXCOLLISION, t[MAXCOLLISION-1]);
    psio_fprintf(psio_stdout,
	"\tTot. No. non-null cells traversed to find correct cell = %7d\n",
						totcollisions);
    psio_fprintf(psio_stdout, "\tCollision Average=%1.3f\n",
	1.0 + (double)totcollisions / ((double) totcollisions+(double) t[0]));
    psio_flush(psio_stdout);
}

print_stats(s)
register struct dict_stat *s;
{
    register int prbs, i = 0;
    register char *p;
    char buf[256];

    if(s == 0) {
	sprintf(buf,
	"t    addr  acc size used holes col0 col1 col2 col3 col4 col+ probes\n"
	);
    }
    else {
	for(prbs=0, i=0; i < MAXCOLLISION; i++)
	    prbs += s->collision[i];
	switch(s->type) {
	    case ds_free_type:		p = "f"; break;
	    case ds_active_type:	p = "a"; break;
	    case ds_systemdict_type:	p = "s"; break;
	}

	sprintf(buf,
		"%s %8x %3d %4d %4d %5d %4d %4d %4d %4d %4d %4d %4d\n",
		p,		 s->addr,
		s->accession,	 s->size,
		s->used,	 s->size - s->used,
		s->collision[0], s->collision[1],
		s->collision[2], s->collision[3],
		s->collision[4], s->collision[5],
		prbs);
    }
    write(dict_stats_fd, buf, strlen(buf));
}

#ifdef TI_UNCOMPLETED_WORK
hashpict(ee)
    register struct execution_environment *ee;
{
    register struct object *k, *keyptr, *endptr, *t;
    register int i, size;
    unsigned char coll[100 + INITIAL_SYSTEMDICT_SIZE * 2]; /* size guess */

    size = system_dictionary->corpus.dictionary.size;

    keyptr = system_dictionary->corpus.dictionary.objects;
    endptr = system_dictionary->corpus.dictionary.objects + size;

    assert((endptr - keyptr) < sizeof(coll));
    memset((char *) coll, 0, sizeof(coll));
    for(k = keyptr; k < endptr; k += 2) {
	register int hval;
	if(k->type == null_type)
		continue;
	hash_object(hval, k);
	i = hash_index(hval, size);
	t = &keyptr[i];
	while (t->type != null_type) {
	    if (equal_object(t, k))
		break;
	    coll[(k - keyptr)]++;
	    t -= 2;
	    if (t < keyptr)
		t = &endptr[-2];
	}
	assert(equal_object(t, k) != 0);
    }
    for(i=0, k = keyptr; k < endptr; k += 2, i += 2) {
	if(k->type != null_type) {
		psio_fprintf(psio_stdout, "%5d ", coll[i]);
		decode_object(psio_stdout, k[0], 1);
		psio_fprintf(psio_stdout, "\n");
	}
	else
		psio_fprintf(psio_stdout, "     <EMPTY>\n");
    }
    ee->optop--;
    object_decref(ee->optop);
    psio_setblockok(psio_stdout);
    psio_flush(psio_stdout);
}
#endif /* TI_UNCOMPLETED_WORK */



int
sort_compar(i, j)
    int *i, *j;
{
    return (*i >= *j)
	? ((*i == *j) ? 0 : 1)
	: -1;
}


/*
 *  dict /dictstat
 *	size load Smean Smedian Smax Sstd-dev Fmean Fmedian Fmax Fstd-dev
 *
 *  Where:
 *	size: number of key/value slots in the dictionary
 *	load: fraction of those key/value slots used
 *	Smean: mean number of probes to do a sucessful lookup
 *	Smedian: median number of probes to do a sucessful lookup
 *	Smax: maximum number of probes to do a sucessful lookup
 *	Sstd-dev: standard deviation of sucessful lookup costs
 *	Fmean: mean number of probes to do a unsucessful lookup
 *	Fmedian: median number of probes to do a unsucessful lookup
 *	Fmax: maximum number of probes to do a unsucessful lookup
 *	Fstd-dev: standard deviation of unsucessful lookup costs
 */
#ifdef TI_UNCOMPLETED_WORK
dictstat(ee)
    struct execution_environment *ee;
{
    struct corpus *dict;
    register struct dictent *k, *keyptr, *endptr, *t;
    register int i, size;
    unsigned int *probes, *failures;
    int num_keys, tot_probes, tot_fails;
    int blockok;
    double Smean, Fmean, Sstddev, Fstddev, tfl;

    if (ee->optop[-1].type != dictionary_type) {
	ee->error_code = typecheck_error_code;
	return;
    }
    dict = corpus_of(ee->optop[-1]);
    size = dict->corpus.dictionary.size;
#if defined(SYSV) && !defined(sun)
    probes = (unsigned int *) malloc((size/2) * sizeof(int));
    failures = (unsigned int *) malloc((size/2) * sizeof(int));
#else
    probes = (unsigned int *) alloca((size/2) * sizeof(int));
    failures = (unsigned int *) alloca((size/2) * sizeof(int));
#endif /* SYSV */

    keyptr = dict->corpus.dictionary.objects;
    endptr = dict->corpus.dictionary.objects + size/2;

    memset((char *) probes, 0, (size/2) * sizeof(int));
    memset((char *) failures, 0, (size/2) * sizeof(int));
    num_keys = 0;
    for(k = keyptr; k < endptr; k += 2) {
	register int hval;
	/*
	 * compute distance to next empty slot
	 */
	t = k;
	failures[(k - keyptr)] = 1;
	while (t->type != null_type) {
	    failures[(k - keyptr) / 2]++;
	    if (t < keyptr)
		t = &endptr[-2];
	}

	if(k->key.type == null_type)
		continue;
	num_keys++;
	/*
	 * compute how far from this slot this key hashes in
	 */
	hash_object(hval, &k->key);
	i = hash_index(hval, size);
	t = &keyptr[i];
	while (t->type != null_type) {
	    probes[(k - keyptr) / 2]++;
	    if (equal_object(t, k)
		break;
	    if (t < keyptr)
		t = &endptr[-2];
	}
	assert(equal_object(t, k) != 0);
    }
    object_decref(ee->optop - 1);

    /*
     * First, size and load
     */
    set_integer_object(ee->optop - 1, size/2);
    set_real_object(ee->optop, num_keys/(size/2));

    qsort((char *) probes, size/2, sizeof(int), sort_compar);
    qsort((char *) failures, size/2, sizeof(int), sort_compar);

    tot_probes = 0;
    tot_fails = 0;
    for(i=0; i < size/2; i++) {
	tot_probes += probes[i];
	tot_fails += failures[i];
    }
    Smean = (double) tot_probes / (double) num_keys;
    Fmean = (double) tot_fails / (double) (size/2);
    /*
     * Now do mean, median, and max for both failures and success
     */
    set_real_object(ee->optop + 1, tot_probes/ num_keys);
    set_real_object(ee->optop + 5, tot_fails/(size/2));
    set_integer_object(ee->optop + 2, probes[size/2 - num_keys/2 - 1]);
    set_integer_object(ee->optop + 6, failures[size/4 - 1]);
    set_integer_object(ee->optop + 3, probes[size/2 - 1]);
    set_integer_object(ee->optop + 7, failures[size/2 - 1]);

    /*
     * Now calculate the standard deviation for success and failure
     */
    Sstddev = 0;
    Fstddev = 0;
    for(i=0, k = keyptr; k < endptr; k++, i++) {
	if(!is_null_dictent(k)) {
	    tfl = ((double) probes[i] - Smean);
	    Sstddev += tfl * tfl;
	}
	tfl = ((double) failures[i] - Fmean);
	Fstddev += tfl * tfl;
    }
    Sstddev = Sstddev / (((double) num_keys / 2) - 1);
    Fstddev = Fstddev / (((double) size / 4) - 1);
    Sstddev = sqrt(Sstddev);
    Fstddev = sqrt(Fstddev);
    set_real_object(ee->optop + 4, (float) Sstddev);
    set_real_object(ee->optop + 8, (float) Fstddev);

    ee->optop += 9;
#if defined(SYSV) && !defined(sun)
    free(probes);
    free(failures);
#endif
    return;
}
#endif
#endif /* TI_UNCOMPLETED_WORK */

initialize_dict_trace()
{
#ifdef DICT_TRACE
#ifdef TI_UNCOMPLETED_WORK
    define_operator("dict_trace", dict_trace, 0, 1, 0);
    define_operator("dict_stats", dict_stats, 0, 1, 0);
    define_operator("hashpict", hashpict, 0, 1, 0);
    define_operator("keywordstats", keywordstats, 0, 0, 2);
    define_operator("dictstat", dictstat, 0, 1, 9);
#endif /* TI_UNCOMPLETED_WORK */
#endif
}
