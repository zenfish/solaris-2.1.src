/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident  "@(#)macdef.h	6.2 of 28 Nov 1989"
#ident	"@(#)lxprof:bblk/macdef.h	1.8"

/* These #defines are used in declaring the coverage array for a function. */

/* #define strings used to declare the coverage array for a function */
#define _MAKELOC	"\t.local\t__coverage.%s\n"
#define _COVDEF		"\t__coverage.%s=.C%d\n"
#define _TROUBLE	"\t__trouble=.C%d\n"
/* assembler bug prevents this.  ignore until we see if needed */
/*#define _SIZE	 	"\t.size\t__coverage.%s,.C%d.len\n" */
#define _SIZE	 	"\t.size\t.C%d,.C%d.len\n"

/* #define strings used to allocate memory space for the coverage array */
#define _LABEL		".C%d:\n"                       /* memory label */
#define _LENDEF		"\t.C%d.len=.-.C%d\n"	/* define struct size */
#define _WORD		"\t.word\t%d\n"		/* putout a number */
#define _SKIP		"\t.skip\t%d\n"                 /* memory allocation */
#define _ALIGN          "\t.align\t4\n"		/* word alignment for labels */
#define _POPSECTION	"\t.popsection\n"	/* restore prior scn */
#define _PUSHSECTION	"\t.pushsection \"%s\"\n"	/* set new scn */


/* 3B specific #defines */
#if MACH_IS_m32

#define _WORD1		"\t.word\t8:0,24:0\n"           /* byte alignment */
#define _WORD2		"\t.word\t16:0,16:0\n"          /* byte alignment */
#define _WORD3		"\t.word\t24:0,8:0\n"           /* byte alignment */

/* the #define string for the coverage instruction */
/* NB +4 to skip word with #bblks. */
#define _LCOVERAGE	"\taddw2\t&1,.C%d+4+%d\n"	/* for lprof */

/* #define strings for saving condition codes (cc) */
#define _DEFSCC		".SCC:\n\t.word\t0\n"		/* memory alloc */
#define _SAVECC		"\tstsm\t&1,.SCC\n\tgcc\t%%r0\n"	/* save cc */
#define _RESTORECC	"\tscc\t%%r0\n\tlsm\t&1,.SCC\n"		/* restore cc */

#endif


/* i386 specific #defines */
#if MACH_IS_i386

/* the #define strings for the coverage instructions */
#define _LCOVERAGE      "\tinc\t.C%d+4+%d\n"		/* for lprof */

/* #define strings for saving condition codes */
#define _DEFSCC         ""
#define _SAVECC         "\tpushf\n"              /* save condition codes */
#define _RESTORECC      "\tpopf\n"               /* restore condition codes */

#endif

#if MACH_IS_sparc

/* uses add without condition codes, so no need to save and restore */
/* uses %g1 and %g2 Is this ok? */
/* we need another definition for PIC mode */
#define _LCOVERAGE    "\tset\t.C%d,%%g1;\n\tset\t%d,%%g2;\n\tadd\t%%g1,%%g2,%%g2;\n\tld\t[%%g2],%%g1;\n\tadd\t%%g1,1,%%g1;\n\tst\t%%g1,[%%g2]\n"

#endif

