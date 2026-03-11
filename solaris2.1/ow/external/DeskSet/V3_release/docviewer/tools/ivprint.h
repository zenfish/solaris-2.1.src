#ifndef	_IVPRINT_H_
#define	_IVPRINT_H_

#ident "@(#)ivprint.h	1.4 04 Feb 1992 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <errno.h>
#include <new.h>
#include <signal.h>
#include <ctype.h>
#include <string.h>
#include <doc/abclient.h>
#include <doc/psdoc.h>
#include <doc/pgrange.h>
#include <doc/book.h>
#include <doc/dvlink.h>
#include <toklst.h>

/*
 * We have to undef all the macros defined in varargs.h (va_alist, va_arg,
 * va_dcl, va_end, va_list, and va_start) because we want to use the defines
 * in stdarg.h and XView wants to use varargs.h and the two of them
 * (varargs.h and stdargs.h) won't play together.
 */

#ifdef _sys_varargs_h
#undef va_alist
#undef va_arg
#undef va_dcl
#undef va_end
#undef va_list
#undef va_start
#endif /* _sys_varargs_h */

#include <stdarg.h>


// Defined constants
#ifndef	MAXPATHLEN
#define	MAXPATHLEN	1024
#endif	/* MAXPATHLEN */

// Defined character constants
#define		COLON		(char) 0x3a
#define		COMMA		(char) 0x2c
#define		SPACE		(char) 0x20

typedef enum {
	NULL_STREAM,
	PIPE_STREAM,
	FILE_STREAM
} StreamType;

class	OUTFILE {
private:
	FILE	       *fptr;
	STRING		jobTitle;
	STRING		oname;
	STRING		ncopies;
	StreamType	type;

#if	defined(_SIG_PF) || !defined(SVR4)
	SIG_PF		saveSig;
#else
	void (*saveSig)(int);	// saveSig is ptr to func (int) returning void
#undef	SIG_DFL
#undef	SIG_ERR
#undef	SIG_IGN

#define	SIG_DFL	(void(*)(int))0
#define	SIG_ERR	(void(*)(int))-1
#define	SIG_IGN	(void(*)(int))1

#endif

public:
	OUTFILE(StreamType type, STRING &ncopies, STRING &name, STRING &title);
       ~OUTFILE();

	FILE	       *Fptr()		{ return(fptr); }
	void		Flush()		{ (void) fflush(fptr); }

	STATUS		Init();
	BOOL		IsInited()
	{
		return((fptr) ? BOOL_TRUE : BOOL_FALSE);
	}
};


// Routines used
void	CleanStr(char	       *string);

void	DelSpaces(char	       *string);

STATUS	GetList(STRING	       &path,
		TOKLST	       *list);

STATUS	InitAnswerBook();

void	NewHandler();

STATUS	PrintDoc(BOOL		prToFile,
		 STRING	       &oname,
		 STRING	       &ncopies,
		 BOOL		revPages,
		 STRING	       &link);

int	PrintFile(TOKLST       &file,
		  STRING       &dir,
		  int		pgnum,
		  BOOL		rev,
		  FILE	       *ofptr);

STATUS	PrintList(TOKLST       &fileLst,
		  STRING       &docDir,
		  int		pgnum,
		  BOOL		revPages,
		  OUTFILE      &ofile);

STATUS	PrintPages(PSDOC       &psdoc,
		   int		begPage,
		   int		endPage,
		   BOOL		reverse,
		   FILE	       *ofptr);

STATUS	SendPage(PSDOC	       &psdoc,
		 int		page,
		 FILE	       *fptr);

STATUS	SendDoc(PSDOC	       &psdoc,
		FILE	       *ofptr);

void	Usage();

#endif	/* _IVPRINT_H_ */
