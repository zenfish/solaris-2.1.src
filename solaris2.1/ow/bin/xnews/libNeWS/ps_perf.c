#ident "@(#)ps_perf.c	24.20 92/01/27 LIBNEWS SMI"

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

#include <sys/time.h>
#include <sys/resource.h>
#include <sys/file.h>

#ifdef SYSV
#include <sys/rusage.h>
#endif


#ifdef DICT_TRACE

int dict_trace_fd = -1;
int dict_stats_fd = -1;
int dict_trace_flg;
int dict_stats_flg;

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

static report_magic_dict_operation(k, v, ro)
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
#endif

#ifdef GPROF_HOOKS
/*
 * The following function is only useful when doing performance
 * monitoring of the server on Sun systems.
 */

/*
 * moncontrol - make a call to the moncontol function.  Controls prof level
 */
static int
moncontrol_prim(ee)
    register struct execution_environment *ee;
{
    struct object *flag;

    /* int => - */

    check_ostackunderflow(1);

    flag = ee->ostack_ptr - 1;

    if (flag->type != integer_type) {
	declare_error(typecheck);
    } else
	moncontrol(flag->value.integer);

    adj_ostack(-1);

    JUMP_OLD;
}


/* mondump()
 *
 * Force output of collected profiling information to a given
 * filename. The various counters are intialized and monitoring is
 * turned off. Use in conjunction with moncontrol operator.
 */
#ifdef SYSV
#include <mon.h>
#else
#include <a.out.h>
extern etext();
#endif

#if defined(i386)
extern _start();
#endif

#define GMON_OUT "gmon.out"

static int
mondump_prim(ee)
    register struct execution_environment *ee;
{
    struct object *filename;
    struct corpus *b;
    char fname[30];

    /* string => - */

    filename = ee->ostack_ptr - 1;

    if (!is_string_type(filename->type)) {
	declare_error(typecheck);
    } else if (!is_readable(filename)) {
	declare_error(invalidaccess);
    }

    b = corpus_of(*filename);
    xnewscopy(fname,
        (char *)&b->corpus.string.chars[filename->value.substring.start],
	(int)filename->value.substring.length);
    fname[((int)filename->value.substring.length)] = '\0';

#if defined(SYSV)
	monitor((int (*)())0, (int (*)())0, (WORD *)-1, 0, 0);
#else /* SYSV */
    monitor(0);
#if defined(i386)
    monstartup(_start,etext);
#endif
#if defined(mc68000) || defined(sparc)
    monitor(0x02000,etext,(int *)-1);
#endif
#endif	/* SYSV */

    moncontrol(0);
    rename(GMON_OUT,fname);

    object_decref(filename);
    adj_ostack(-1);

    JUMP_OLD;
}
#endif

static int
rusage_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *ostack_ptr;
    struct rusage ru;

    check_ostackoverflow(9);
    ostack_ptr = ee->ostack_ptr;

#if defined(SYSV) && defined(sun)
    memset(&ru, 0, sizeof(ru));
#else
    getrusage(RUSAGE_SELF,&ru);
#endif
 
#if defined(SYSV) && defined(sun)
    set_real_object(ostack_ptr, (ru.ru_utime.tv_sec));
    set_real_object(ostack_ptr+1,(ru.ru_stime.tv_sec)); 
#else
    set_real_object(ostack_ptr, (ru.ru_utime.tv_sec +
				   (ru.ru_utime.tv_usec/1000000.0)));
    set_real_object(ostack_ptr+1,(ru.ru_stime.tv_sec +
				   (ru.ru_stime.tv_usec/1000000.0))); 
#endif
    set_integer_object(ostack_ptr+2, ru.ru_minflt);
    set_integer_object(ostack_ptr+3, ru.ru_majflt);
    set_integer_object(ostack_ptr+4, ru.ru_nswap);
    set_integer_object(ostack_ptr+5, ru.ru_inblock);
    set_integer_object(ostack_ptr+6, ru.ru_oublock);
    set_integer_object(ostack_ptr+7, ru.ru_nvcsw);
    set_integer_object(ostack_ptr+8, ru.ru_nivcsw);

    adj_ostack(9);

    JUMP_OLD;
}

initialize_ps_perf()
{
#ifdef DICT_TRACE
    define_operator("dict_stats", dict_stats_prim);
    define_operator("dict_trace", dict_trace_prim);
    define_operator("dictstat", dictstat_prim);
    define_operator("hashpict", hashpict_prim);
    define_operator("keywordstats", keywordstats_prim);
#endif

#ifdef GPROF_HOOKS
    define_operator("moncontrol", moncontrol_prim);
    define_operator("mondump", mondump_prim);
#endif
}



dno_ps_perf(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("rusage", rusage_prim, NeWSPackage);
}
