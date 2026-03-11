#pragma ident "@(#)glbvars.h	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *	from
 * glbvars.h 2.2 90/01/18
 */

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


/**************************** TYPEDEFS, ETC ***********************************/



typedef union {
    int32    i;
    fract    f;
    char    *p;
}   f3arg;

typedef struct {
    bool     constant;	/* only used in global memory */
    char     funix;
    f3arg    arg;
}   f3pair;

typedef struct _objhead {
    struct _objhead
	    *link;
    int32    size;
#ifdef FOLIO_DEBUG
    char    *tag;
#endif
}   objhead;

typedef struct {	/* used only for the global memory object */
    objhead  head;
/*  f3pair   data */
}   gmem;
#define	gmemdatap(p)		((f3pair *)((gmem *)(p) + 1))
#define	gmembytes(entries)	(sizeof(gmem) + (entries)*sizeof(f3pair))

typedef struct {
    objhead  head;
    short    entries;
/*  fract    data[entries];	*/
}   f3array;
#define	f3arraydatap(ap)	((fract *)((f3array *)(ap) + 1))
#define	f3arraybytes(entries)	(sizeof(f3array) + (entries)*sizeof(fract))

typedef struct {
    objhead  head;
    short    locals;	/* # of locals required (>=0) */
    short    args;	/* # of arguments following*/
/*  f3arg    arg[args];	   arguments for the functions indexed by <funix> */
/*  char     funix[...];   function indeces */
}   f3proc;
#define	f3procargp(pp)		((f3arg *)((f3proc *)(pp) + 1))
#define	f3procfunixp(pp)	((char *)(f3procargp(pp) + (pp)->args))
#define	f3procbytes(funixs,args)	 (sizeof(f3proc)		\
					+ (args)*sizeof(f3arg)		\
					+ funixs)

typedef struct {
    objhead  head;
    short    args;	/* # of arguments following*/
/*  f3arg    arg[args];	   arguments for the functions indexed by <funix> */
/*  char     funix[...];   function indeces */
}   f3block;
#define	f3blockargp(bp)		((f3arg *)((f3block *)(bp) + 1))
#define	f3blockfunixp(bp)	((char *)(f3blockargp(bp) + (bp)->args))
#define	f3blockbytes(funixs,args)	 (sizeof(f3block)		\
					+ (args)*sizeof(f3arg)		\
					+ funixs)

/******************************************************************************/

#define	HTABCACHE	128	/* number of consecutive entries cached
				   for the fonts' hashing tables        */
typedef struct _pstate {
    struct _pstate		/* these pointers must be the first two items */
	    *morerecent,
	    *lessrecent;

    bool     active;

    objhead  myobjects;	   /* link,size of objects allocated		      */

    char    *fontname;      /* font identification                            */
    FLOAT    fontbbox[4];   /* font bounding box                              */
    int32    htabdisp;      /* displacement, in bytes, of the hashing table   */
    int32    htabslog;
    int32    htabsize;      /* hashing table size; htabsize = 2^htabslog      */
    int32    htabcachebase; /* lowest entry cached (in htabcache[0])          */
    int32    htabcache[HTABCACHE];	/* consecutive cached entries	      */
    int32    preambledisp;
    int32    sumtextbytes;  /* sum of the all the text bytes in the font file */
    bool     encrypt;       /* record if encryption is on or not              */

    fract    pixratio;      /* pixel ratio (actual/ideal)                     */
    fract    a,b,c,d;       /* coefficients of font->raster,                  */
    int8     lshift;	    /*   divided by 2<<lshift                         */
    f3pair  *global0,
	    *globall;
}   pstate;

/******************************************************************************/

int32		 ALLOCATED,	/* current dynamic allocation (bytes)	      */
		 ALLOWED;	/* decache prompting limit		      */
char		*HI;

struct _pstateptrs {
    struct _pstate
	*morerecent,		/* least recently used */
	*lessrecent;		/* most  recently used */
}    PSTATES;			/* linked list of preamble states */

pstate		*PSP;		/* current pstate                             */

FILE		*FP;		/* last opened file pointer                   */
char		*FNAME;		/* last opened file name		      */

f3pair		*GLOBAL0,	/* cached pointers to the global area of the  */
		*GLOBALL;	/* current preamble state                     */

f3pair		*LOCALB,	/* base of the region                         */
		*LOCAL0,	/* address of local #0 in current proc        */
		*LOCALL,	/* lowest address above current proc's locals */
		*LOCALE;	/* end of allocated region                    */

f3pair		*SB,*SP,*SL;	/* operand stack */

int32		 ERRORCODE;
jmp_buf		 ERRORJMP;

#define		 STACKSIZE	1000	/* f3pairs */
#define		 LOCALSIZE	 500	/* f3pairs, after 25, 50 and 100 */
