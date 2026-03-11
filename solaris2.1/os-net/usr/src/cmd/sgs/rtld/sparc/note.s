/*
 *	Copyright (c) 1990, 1991 Sun Microsystems, Inc.
 */
#include	"sgs.h"
#include	"profile.h"

#ident	"@(#)note.s	1.2	92/07/14 SMI"

#ifndef	lint

	.file	"note.s"

	.section	".note"
	.align	4
	.word	note_e - note_s
	.word	0
	.word	0
note_s:
	.ascii		SGU_PKG
	.byte		" "
	.ascii		SGU_REL
	.byte		"\n"
#ifdef	PROF
	.ascii		"\tprofiling enabled"
#ifdef	PRF_RTLD
	.ascii		"  (with mcount)"
#endif
	.ascii		"\n"
#endif
#ifdef	DEBUG
	.ascii		"\tdebugging enabled\n"
#endif
note_e:

#endif
