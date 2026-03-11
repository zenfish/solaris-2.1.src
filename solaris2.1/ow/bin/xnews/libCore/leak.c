#ident "@(#)leak.c	1.6 92/01/27 LIBCORE SMI"

/*
**   ----------------------------------------------------------------- 
**          Copyright (C) 1986,1991  Sun Microsystems, Inc
**                      All rights reserved. 
**            Notice of copyright on this source code 
**            product does not indicate publication. 
**   
**                    RESTRICTED RIGHTS LEGEND: 
**   Use, duplication, or disclosure by the Government is subject 
**   to restrictions as set forth in subparagraph (c)(1)(ii) of 
**   the Rights in Technical Data and Computer Software clause at 
**   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
**   FAR Supplement. 
**   ----------------------------------------------------------------- 
*/


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#ifndef SYSV

/*
**	The following is extreamly non-portable, as it assumes
**	knowledge about the CPU's stack frame and object
**	file symbol layout.
**
**	In particular, this needs to be modified to use ELF objects...
**		-JMP, April, 1991
*/

#if defined(DEBUG) || defined(REF_TRACE)

#include <NeWS/PostScript.h>


extern char	*serverpath;

int mem_trace;
int all_preallocs;	/* If !0, then account for all reallocs. Othewise
			 * only account for reallocs on mem allocated
			 * during the findleak window.
			 */
static struct object reallocs;
static struct object noreallocs;

#ifdef sparc
#include	<sys/param.h>
#include	<sun4/frame.h>
#include	<setjmp.h>
#endif

static PSFILE *trace_file;

static DICT *tracedict;

#define LINEBUFSIZ 	4096 


findleaks_prim(ee)
    struct execution_environment *ee;
{
    struct object *inputarg;
    int *lines;
    struct object *file;
    int len;
    int nargs;
    struct object key, value;
    DictEnumState	es, DictEnumInit();
    static read_syms;
    static struct object tracedictref;
    static struct object outfile;

    inputarg = &ee->ostack_ptr[-1];

    nargs = 1;
    if (is_file_type(inputarg->type)) {
	file = inputarg;
	all_preallocs = 1;	/* default */
    }
    else if (inputarg->type == name_type) {
	nargs = 2;
	file = &inputarg[-1];
	if (!is_file_type(file->type)) {
	    declare_error(typecheck);
	}
	if (equal_object(inputarg, &noreallocs)) {
	    all_preallocs = 0;
	}
	else if (equal_object(inputarg, &reallocs)) {
	    all_preallocs = 1;
	}
	else {
	    declare_error(undefined);
	}
    }
    else if (inputarg->type != null_type) {
	declare_error(typecheck);
    }

    if (read_syms++ == 0) {
        getsymbols(serverpath);
    }

    if (inputarg->type == null_type && tracedict) {
        int *lines = (int *)ALLOCATE_LOCAL(LINEBUFSIZ*sizeof(unsigned long));
	struct corpus *c;
	mem_trace = 0;		/* No accounting */
	assert(trace_file != 0);
        es = DictEnumInit(tracedict); 
        while (DictEnumNext(&key, &value, &es)) {
	    assert(is_string_type(value.type));
	    c = corpus_of(value);
	    len = c->corpus.string.size; 

	    /* Don't assume proper alignment */
            xnewscopy((char *)lines, c->corpus.string.chars, len);

	    /* Print mem address, num bytes requested */
	    psio_fprintf(trace_file,"addr %#x   size %d\n", lines[0], lines[1]);
	    /* Print func|lineno */
	    len /= sizeof(unsigned long);
	    print_traceback(trace_file, &lines[2], len-2);
	}
	psio_flush(trace_file);
	trace_file = 0;
	decref(tracedictref);
	tracedict = 0;
	object_decref(&outfile);
	clear_object(&outfile);
	DEALLOCATE_LOCAL(lines);
   }
   else if (inputarg->type != null_type) {
	mem_trace = 0;
	assert(is_file_type(file->type));
	if (outfile.type == file_type)
	    object_decref(&outfile);	/* release old file reference */
	outfile = *file;	/* Save a copy, don't decref input arg */
        if ((trace_file = corpus_of(*file)->corpus.file.outbuf) == NULL) {
	    declare_error(invalidaccess);
        }
	if (tracedict) 
	    decref(tracedictref);	/* Throw old dict away */
	tracedict = (DICT *) new_composite(server_pool, &tracedictref,
			dictionary_type, 60000, (char *)NULL);
	if (tracedict == 0) {
	    declare_error(VMerror);
	}
	mem_trace = 1;		/* Accounting on */
    }
    adj_ostack(-nargs);
    JUMP_OLD;
}

int isaccounted(addr)
    unsigned long addr;
{
    struct object key;
    set_integer_object(&key, addr);
    return FindObjectInDict(key, tracedict) != 0;
}

print_traceback(fp, line, len)
    PSFILE *fp;
    int *line;
    int len;
{
    int i;
    for (i=0; i < len; ++i) {
	if (findsym(line[i], fp) == 0)
	   break;
    }
    psio_fprintf(fp, "\n");
}

void
pstack_trace(addr, size)
unsigned addr, size;
{
    int n;
    struct corpus *c;
    struct object key, value;
    jmp_buf     l;


    mem_trace = 0; /* No accounting (and recursion) if dict grows/shrinks */

    set_integer_object(&key, addr);
    if (size == 0xffffffff) {
	DeleteObjectFromDict(key, tracedict);
    } else {
	unsigned long *lineaddr = (unsigned long *)
			ALLOCATE_LOCAL(LINEBUFSIZ * sizeof(unsigned long));

	lineaddr[0] = addr;
	lineaddr[1] = size;

        setjmp(l);
        n = traceback((caddr_t) l[2], &lineaddr[2], LINEBUFSIZ - 2); 
	n += 2;	/* add address and number of bytes */
	n *= sizeof(unsigned long);	/* Express in bytes */

        c = new_composite(current_pool, &value, string_type, n, (char *)NULL);
        assert(c != 0);
        xnewscopy(c->corpus.string.chars, (char *)lineaddr, n);
        assert(define_object_in_dictionary(key, value, tracedict, 0)
						    == no_error_code);
	DEALLOCATE_LOCAL(lineaddr);
    }
    mem_trace = 1;
}


traceback(sp, lineaddr, len)
    caddr_t	sp;
    unsigned *lineaddr;
    int len;
{
    int i;
    struct frame	*fp;
    u_int		tospage;

    asm("ta 3");		/* flush windows */

    tospage = (uint) btoc(sp);
    fp = (struct frame *) sp;

    for (i=0, btoc((u_int)fp) == tospage ;; ++i)	{
	if (fp == fp->fr_savfp)	{
	    psio_fprintf(psio_stderr, "FP loop at 0x%x ", fp->fr_savfp);
	    break;
	}
        assert(i < len);		/* A little defense. */
	lineaddr[i] = fp->fr_savpc;
	fp = fp->fr_savfp;
	if (fp == 0)
	    break;
    }
    return i;
}

 /*
  * Copyright (c) 1989 by Sun Microsystems, Inc.
  */

/*
 * namelist searching routines
 * original code by Kevet Duncombe, 1988
 */


#include <stdio.h>
#include <fcntl.h>
#include <a.out.h>
#include <stab.h>
#include <sys/types.h>
#include <sys/file.h>

#define ALLOCN(count,type)		((type *)alloc((count)*sizeof(type)))

extern int strlen();
extern char *malloc();
extern char *txtcpy();
extern char *bsearch();

#define ISTEXT(x) (((n)->n_type & N_TYPE) == N_TEXT)

typedef struct Symbol {
	union {
		char *name;
		int lineno;
	} as;
	unsigned addr;
} Symbol;

static int procs,lines;
static Symbol *proc,*line;

/*	Placed in the public domain by Kevet Duncombe, 1988 */
char *
txtcpy(dst,src)
	char *dst,*src;
{
	while(*src != '\0') *dst++ = *src++;
	*dst = '\0';
	return(dst);
}

/*	Placed in the public domain by Kevet Duncombe, 1988 */

/*	Binary search routine similar to the Plato -finds-.  If obj is found,
 *	it returns the ordinal (1..number) of the FIRST matching object.  If
 *	not found it returns a negative number indicating the slot where the
 *	object belongs.  Note that this might be the first slot past the end
 *	of the list.
 */
int
finds(obj, tab, num, len, cmp)
	char *obj;
	char *tab;
	int num;
	int len;
	int (*cmp)();
{
	int c;
	char *p;
	int l,m,r;

	if (num < 1) return(-1);
	tab -= len;
	l = 1;
	r = num;
	while(l <= r) {
		m = (l+r) >> 1;
		p = tab + m*len;
		c = (*cmp)(obj,p);
		if (c == 0) {			/* found one; scan backwards fo
r first */
			for(p -= len; m > 1 && (*cmp)(obj,p) == 0; p -= len)
				--m;
			return(m);
		}

		if (c > 0)	l = m+1;	/* no match; move boundry */
		else		r = m-1;
	}
	if (c > 0) ++m;
	return(-m);
}


void
pdie()
{
	perror("");
	exit(1);
}

char *
alloc(bytes)
	int bytes;
{
	char *p = malloc((unsigned)bytes);
	if (p == 0) {
		fprintf(stderr, "Not enough memory\n");
		exit(1);
	}
	bzero(p,bytes);
	return(p);
}

static int
scmp(a,b)
	Symbol *a,*b;
{
	if		(a->addr < b->addr)
		return(-1);
	else if (a->addr > b->addr)
		return(1);
	else
		return(0);
}

/*	Read the symbols from the executable */
getsymbols(path)
	char *path;
{
	int f;
	int syms;
	int namelen;
	char *sym,*str,*name;
	struct exec e;
	struct nlist *n;
	unsigned long i;

	/* read the raw symbol table */
	f = open(path,O_RDONLY);
	if (f == -1) {
		fprintf(stderr, "can't open %s\n",path);
		pdie();
	}

	if (read(f,&e,sizeof(e)) != sizeof(e)) {
		fprintf(stderr, "can't read header\n");
		pdie();
	}

	sym = alloc(e.a_syms);
	lseek(f,N_SYMOFF(e),L_SET);
	if (read(f,sym,e.a_syms) != e.a_syms) {
		fprintf(stderr,"can't read symbols\n");
		pdie();
	}
	syms = e.a_syms/sizeof(struct nlist);

	lseek(f,N_STROFF(e),L_SET);
	if (read(f,&i,4) != 4) {
		fprintf(stderr,"can't read string length\n");
		pdie();
	}

	str = alloc(i);
	lseek(f,N_STROFF(e),L_SET);
	if (read(f,str,i) != i) {
		fprintf(stderr,"can't read strings\n");
		pdie();
	}
	
	/* count the text symbols */
	procs = lines = 1;
	namelen = 1;
	for(i = 0, n = (struct nlist *)sym; i < syms; ++i, ++n) {
		if (n->n_type == 0x44) {
			++lines;
		}
		else if (ISTEXT(n) && *(str+n->n_un.n_strx) == '_') {
			namelen += strlen(str+n->n_un.n_strx)+1;
			++procs;
		}
	}

	/* copy them into the local structure */
	name = ALLOCN(namelen,char);
	proc = ALLOCN(procs,Symbol);
	line = ALLOCN(lines,Symbol);
	proc[0].addr = 0;
	proc[0].as.name = name;
	line[0].addr = 0;
	line[0].as.lineno = 0;
	*name++ = 0;
	procs = lines = 1;
	for(i = 0, n = (struct nlist *)sym; i < syms; ++i, ++n) {
		if (n->n_type == 0x44) {
			line[lines].addr = n->n_value;
			line[lines].as.lineno = n->n_desc;
			++lines;
		}
		else if (ISTEXT(n) && *(str+n->n_un.n_strx) == '_') {
			proc[procs].addr = n->n_value;
			proc[procs].as.name = name;
			name = txtcpy(name,str+n->n_un.n_strx)+1;
			++procs;
		}
	}
	qsort(proc,procs,sizeof(Symbol),scmp);
	qsort(line,lines,sizeof(Symbol),scmp);

	/* free the input buffers */
	free(sym);
	free(str);
	close(f);
}

/*	Convert an address into a meaningful string in buffer */
findsym(addr, stream)
	unsigned addr;
	PSFILE *stream;
{
	char *name;
	int p,l;
	Symbol findme;
	findme.addr = addr;
	p = finds(&findme,proc,procs,sizeof(Symbol),scmp);
	l = finds(&findme,line,lines,sizeof(Symbol),scmp);
	name = proc[-p-2].as.name;
        if (p > 0) {
	    name = proc[p-1].as.name;
	    if (name[1] == 'm' && strcmp(name, "_main") == 0)
		return(0);
	    psio_fprintf(stream,"\t%s\n", &name[1]);
	}
        else if (l > 0) {
	    if (name[1] == 'm' && strcmp(name, "_main") == 0)
		return(0);
	    psio_fprintf(stream,"\t%s (%d)\n", &name[1], line[l].as.lineno);
	}
        else {
	    if (name[1] == 'm' && strcmp(name, "_main") == 0)
		return(0);
	    psio_fprintf(stream,"\t%s (%d)\n", &name[1], line[-l-2].as.lineno);
	}
	return(1);
}


initialize_leaks() {
    define_operator("findleaks", findleaks_prim);
    reallocs =   new_name_from_str("reallocs");
    noreallocs = new_name_from_str("noreallocs");
}
#endif /* REF_TRACE || DEBUG */

#endif SYSV
