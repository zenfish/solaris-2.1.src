/*
 *	compat_common.h
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)compat_common.h	1.3	92/07/14 SMI"

#include <malloc.h>
#include <sys/types.h>
#include <rpcsvc/ypclnt.h>

#ifndef	__NSW_PASSWD_COMPAT_DB
#define	__NSW_PASSWD_COMPAT_DB	"passwd_compat"
#endif	__NSW_PASSWD_COMPAT_DB
#ifndef	__NSW_GROUP_COMPAT_DB
#define	__NSW_GROUP_COMPAT_DB	"group_compat"
#endif	__NSW_GROUP_COMPAT_DB


typedef struct setofstrings *strset_t;

extern boolean_t	__strset_add	(      strset_t *, const char *);
extern boolean_t	__strset_in	(const strset_t *, const char *);
extern void		__strset_free	(      strset_t *);

/*
 * A perilously thin veneer around innetgr() and getnetgrent(), on the
 *   assumption that there'll be a NIS+ answer to YP netgroups RSN.
 *   Note that there's mucho state lurking behind this interface:
 *   ungood, but some of that is forced by the getnetgrent() interface.
 */
extern boolean_t	__ugroup_in	(const char *group, const char *user);
extern boolean_t   	__ugroup_all_in (const char *group);
extern void		__ugroup_set_gr	(const char *group);
extern void		__ugroup_end_gr	();
extern boolean_t	__ugroup_next_u (char **up);

/*
 * Macros for saving and manipulating passwd/shadow/group structs and, more
 *   importantly, the (char *) and (char **) goodies that they point to.
 * Yes, the interface here is pretty perverse (==== also undocumented).  It
 *   depends on sharing knowledge about the names of variables;  pretty evil,
 *   but it does wonders for reducing duplication of names.
 */

#define DEFINE_STR_BUF(typeofstruct)	\
	struct {			\
		typeofstruct	str;	\
		char		*buf;	\
		size_t		len;	\
	}


#define	DECLARE_VARS(typeofstruct)					\
	typeofstruct	POINTERS;					\
	char		*BUFPTR;					\
	boolean_t	FAILED = B_FALSE;				\
	size_t		BUFLEN = 0;


#define LENGTHOF(x) ((x) == 0 ? 0 : strlen(x) + 1)

	/* Use new value from *SRC; have to copy it */
#define USESRC(field)							\
	POINTERS.field = SRC->field;					\
	field = LENGTHOF(SRC->field);					\
	BUFLEN += field

/* ======= do the right thing with null pointers and zero-length strings; */

#define	CHOOSE(field)							\
	if (OVERRIDE             != 0 &&				\
	    OVERRIDE->field    != 0 &&				\
	    OVERRIDE->field[0] != '\0') {				\
		DST->str.field = OVERRIDE->field;			\
		field	= 0;						\
	} else {							\
		USESRC(field);						\
	}

/* ======= may need to continue CHOOSE() null-proofing here; */
#define PUTDST(field)							\
	if (field != 0) {						\
		memcpy(BUFPTR, POINTERS.field, field);		\
		DST->str.field = BUFPTR;				\
		BUFPTR += field;					\
	}

	/*
	 * Else CHOOSE() already pointed DST->str.field at the value
	 *   stored somewhere in *OVERRIDE, so we're done
	 */

/*
 * ....XX() macros:  same intent as the macros above, but they deal with
 *	(char **) rather than just (char *).
 */

	/* Use new value from *SRC; have to copy it */
#define USESRCXX(field)							\
{									\
	char **sp;							\
									\
	POINTERS.field = SRC->field;					\
	field = 2*sizeof(*sp);						\
	for (sp = SRC->field; *sp != 0; sp++) {				\
		field += sizeof(*sp) + LENGTHOF(*sp);			\
	}								\
	BUFLEN += field;						\
}

/* ====== do the right thing with null pointers and zero-length strings; */

#define	CHOOSEXX(field)							\
	if (OVERRIDE             != 0 &&				\
	    OVERRIDE->field    != 0 &&				\
	    OVERRIDE->field[0] != 0) {				\
		DST->str.field = OVERRIDE->field;			\
		field	= 0;						\
	} else {							\
		USESRCXX(field);					\
	}

#define ALIGN(p, round)	( ((long)(p)) + (-((long)(p)) & ((round) - 1)) )

#define PUTDSTXX(field)							\
	if (field != 0) {						\
		char *ds, **sp, **dp;					\
									\
		dp = (char **)ALIGN(BUFPTR, sizeof(*dp));		\
		DST->str.field = dp;					\
		BUFPTR += field;					\
		ds = BUFPTR;						\
		for (sp = POINTERS.field; *sp != 0; sp++) {		\
			size_t len = LENGTHOF(*sp);			\
			ds -= len;					\
			memcpy(ds, *sp, len);				\
			*dp++ = ds;					\
		}							\
		*dp++ = 0;						\
		if (ds < ((char *)dp)) {				\
			FAILED = B_TRUE;				\
		}							\
	}
	/*
	 * Else CHOOSEXX() already pointed DST->str.field at the value
	 *   stored somewhere in *override, so we're done
	 */


#define GETBUF()							\
	if (DST->len < BUFLEN) {					\
		if (DST->len != 0) {					\
			free(DST->buf);					\
		}							\
		if (0 != (DST->buf = malloc(BUFLEN))) {			\
			DST->len = BUFLEN;				\
		}							\
	}								\
	BUFPTR = DST->buf

#define	AXEBUF(strbuf)							\
	if ((strbuf).buf != 0) {					\
		(strbuf).len = 0;					\
		free((strbuf).buf);					\
		(strbuf).buf = 0;					\
	}
