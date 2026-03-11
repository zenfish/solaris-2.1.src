#ident "@(#)nm.c	24.391/05/21"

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


/*
 * namelist searching routines
 * original code by Kevet Duncombe, 1988
 */

/* REMIND:
 * Should be converted to use the libelf routines for Vr4
 */

#ifdef REF_TRACE

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>


#include <stdio.h>
#include <fcntl.h>
#include <a.out.h>

#include <varargs.h>

#include <stab.h>
#include <sys/types.h>
#include <sys/file.h>

#define ALLOC(type)				((type *)alloc(sizeof(type)))
#define ALLOCN(count,type)		((type *)alloc((count)*sizeof(type)))
#define REALLOCN(p,count,type)	((type *)realloc(p,(count)*sizeof(type)))
#define STRDUP(string)			(strcpy(alloc(strlen(string)+1),string))

extern int strlen();
extern char *strcpy();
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
	register char *dst,*src;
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

#if 0		/* no longer needed - replaced with osi*() - JMP */
void
die(va_alist)
	va_dcl
{
	char *fmt;
	va_list args;

	va_start(args);

	fmt = va_arg(args,char *);
	vfprintf(stderr,fmt,args);
	va_end(args);

	exit(1);
}

void
pdie(va_alist)
	va_dcl
{
	char *fmt;
	va_list args;

	va_start(args);

	fmt = va_arg(args,char *);
	vfprintf(stderr,fmt,args);
	perror("");
	va_end(args);

	exit(1);
}
#endif /* 0 - not needed */

char *
alloc(bytes)
	int bytes;
{
	char *p = malloc((unsigned)bytes);
	if (p == 0) {
		osi_server_shutdown(SHUTDOWN_FATAL,"Not enough memory: %m",
					"nm.c:alloc()");
	}
	memset(p,0,bytes);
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
		osi_server_message(MESSAGE_ERROR, "Can't open \"%s\"",path);
		osi_server_shutdown(SHUTDOWN_FATAL,
			"could not open executable: %m", "nm.c:getsymbols()");
	}
	if (read(f,&e,sizeof(e)) != sizeof(e)) {
		osi_server_shutdown(SHUTDOWN_FATAL,
			"could not read a.out header: %m", "nm.c:getsymbols()");
	}
	sym = alloc(e.a_syms);
	lseek(f,N_SYMOFF(e),L_SET);
	if (read(f,sym,e.a_syms) != e.a_syms) {
		osi_server_shutdown(SHUTDOWN_FATAL,
			"could not read the symbol table: %m",
			"nm.c:getsymbols()");
	}
	syms = e.a_syms/sizeof(struct nlist);

	lseek(f,N_STROFF(e),L_SET);
	if (read(f,&i,4) != 4) {
		osi_server_shutdown(SHUTDOWN_FATAL,
			"can't read string length: %m", "nm.c:getsymbols()");
	}
	str = alloc(i);
	lseek(f,N_STROFF(e),L_SET);
	if (read(f,str,i) != i)
		osi_server_shutdown(SHUTDOWN_FATAL,"can't read strings: %m",
				"nm.c:getsymbols()");
	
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
	FILE *stream;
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
	    fprintf(stream,"|%s", name);
	}
        else if (l > 0) {
	    if (name[1] == 'm' && strcmp(name, "_main") == 0)
		return(0);
	    fprintf(stream,"|%s|%d", name, line[l].as.lineno);
	}
        else {
	    if (name[1] == 'm' && strcmp(name, "_main") == 0)
		return(0);
	    fprintf(stream,"|%s|%d", name, line[-l-2].as.lineno);
	}
	return(1);
}

#endif	/* REF_TRACE */
