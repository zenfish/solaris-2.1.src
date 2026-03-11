/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident   "@(#)store_string.c 1.5 92/06/15 SMI"


/*
 * The store_string routine is given a pointer to a null-terminated string.
 * It moves the string into permanent memory and returns a pointer to the
 * new copy. This is mainly used when calling a routine that returns a string
 * in a static buffer, and you want to keep the string permanently.
 *
 * This routine starts out with a compiled-in buffer. If it runs out of
 * storage in the permanent buffer, it uses malloc to allocate a new one.
 * It maintains a linked list of allocated buffers. If a given string will
 * not fit in the first buffer, it searches through the remaining buffers
 * to see if one of those has enough space left.
 *
 * If the routine is passed a huge string, it may just call malloc directly
 * to store the string.
 *
 * If there is not enought memory to satisfy a malloc, the program complains
 * to stderr and exits; it does not return any errors to caller. This case
 * should be rare enough so that this should never occur.
 *
 * Two variants are also included: store_lc_string (store lower case string)
 * and store_uc_string (store upper case string). These both have the same
 * calling sequence as store_string. The differences are that the stored copy
 * of the string is translated to upper case ( _uc_ ) or lower case ( _lc_ ).
 *
 * I18N Note - These routines are used to make a library. Since their is one
 *             domain "install_msgs" for all the methods which use this library 
 *             gettext() is used instead of dgettext. This avoids a warning by 
 *             xgettext when message files are created.
 *
 */

#include	<stdio.h>
#include	<stdlib.h>
#include	<string.h>
#include	<ctype.h>
#include	<limits.h>	/* To get PATH_MAX */
#include	<locale.h>
#include	"store_string.h"

#define		INIT_PATHS	10	/* Each buffer can hold 10*PATH_MAX */
#define		STRING_SPACE	((INIT_PATHS * PATH_MAX) - 20)
#define		MEMCNULL	(struct mem_control *)NULL
#define		MALLOC		malloc

#ifdef		TESTPROG
#undef		STRING_SPACE
#define		STRING_SPACE	160
#undef		MALLOC
#define		MALLOC	try_malloc
char		*try_malloc(int);
#endif

struct mem_control {
	struct mem_control	*next;	/* Next block in list */
	char			*free;	/* First free byte in string_data */
	int			freesize; /* Amount of free space */
	char			*end;	/* End of string area */
	char			string_data[STRING_SPACE];
};

static struct mem_control	*headp = MEMCNULL;
static struct mem_control	first_memc;

/*
 * Prototypes for locally-defined functions
 */
static void	init_memc(struct mem_control *, struct mem_control *);
static void	nomem();


char *
store_string(char *stringp)
{
	register char		*srcp, *dstp;
	int			string_len;
	struct mem_control	*memp;
	char			*rvalp;

	if (headp == MEMCNULL) {
		init_memc(&first_memc, MEMCNULL);
	}
	memp = headp;

	srcp = stringp;
	string_len = strlen(srcp) + 1;	/* Space for string + NULL */
	while (memp != MEMCNULL) {
		if (memp->freesize >= string_len)
			break;
		memp = memp->next;		/* Try next on list */
	}
	if (memp == MEMCNULL) {		/* No room at the inn */
		if (string_len > STRING_SPACE) {	/* I suppose it might */
			dstp = (char *)MALLOC(string_len);
			memp = MEMCNULL;
			if (dstp == NULL)	/* Sigh */
				nomem();
		} else {	/* Need to allocate new block */
			memp = (struct mem_control *)MALLOC(sizeof *memp);
			if (memp == MEMCNULL)
				nomem();
			init_memc(memp, headp);
		}
	}
	if (memp != MEMCNULL) {
		dstp = memp->free;
		memp->free += string_len;
		memp->freesize -= string_len;
	}

	rvalp = dstp;
	while (*srcp != '\0')
		*dstp++ = *srcp++;
	return (rvalp);
}


/*
 * store_lc_string, store_uc_string - translate alphabetics to all-upper or
 * all-lower case
 */
char *
store_lc_string(char *stringp)
{
	register char		*rp, *mp;

	rp = store_string(stringp);
	for (mp = rp; *mp != '\0'; mp++)
		*mp = tolower(*mp);
	return (rp);
}

char *
store_uc_string(char *stringp)
{
	register char		*rp, *mp;

	rp = store_string(stringp);
	for (mp = rp; *mp != '\0'; mp++)
		*mp = toupper(*mp);
	return (rp);
}


/*
 * Add a new memory structure to the head of the list
 */
static void
init_memc(struct mem_control *newp, struct mem_control *oldp)
{
	newp->next = oldp;
	newp->free = &newp->string_data[0];
	newp->freesize = STRING_SPACE;
	newp->end  = &newp->string_data[STRING_SPACE];
	
	headp = newp;
}


static void
nomem()
{
	fprintf(stderr, "%s\n", gettext("store_string could not allocate memory"));
	exit (1);
}


#ifdef		TESTPROG
/*
 * To unit test these routines, compile as follows:
 *
 *	cc -o store_string -DTESTPROG store_string.c
 *
 * The test program runs through a list of canned tests that should cause
 * most of the code to be exercised.
 */

void	try(char *, int, int, int);

main()
{
	int		ch;

	try("Buffer 1", 10, ch = 'a', 0);
	try("Buffer 1", 20, ++ch, 0);
	try("Buffer 1", 40, ++ch, 0);
	try("Buffer 2", STRING_SPACE - 60, ++ch, 0);
	try("Buffer 1 again", 40, ++ch, 0);
	try("Malloced", STRING_SPACE + 20, ++ch, 0);
	try("Who knows", 40, ++ch, 1);
	try("Who knows", 40, ++ch, 2);
	try("12345", 0, ++ch, 1);
	try("12345", 0, ++ch, 2);
}

static void
try(char *s, int len, int ch, int ulcase)
{
	char		testdata[STRING_SPACE + 50];
	char		*p, *op;
	int		i;

	sprintf(testdata, "%s ", s);
	p = testdata + strlen(s);
	for (i = 0; i < len; i++) {
		*p++ = ch;
	}
	*p++ = '\n';
	*p = '\0';

	switch (ulcase) {
	  case 1:	/* Upper case */
		op = store_uc_string(testdata);
		break;

	  case 2:
		op = store_lc_string(testdata);
		break;

	  default:
		op = store_string(testdata);
		break;
	}
	printf("store_string(%s, %d, %c, %s) returned 0x%x\n",
		s, len, ch,
		ulcase == 0 ? "SAME" : (ulcase == 1 ? "UPPER" : "LOWER"),
		(int)op);

	if (ulcase != 0) {
		printf("Resulting string: %s\n", op);
	}
}

static char *
try_malloc(int len)
{
	char		*p;

	p = (char *)malloc(len);
	printf("malloc(%d) returns ", len);
	if (p == NULL)
		printf("NULL\n");
	else
		printf("0x%x; end = 0x%x\n", (int)p, (int)(p + len));
	return (p);
}

#endif
