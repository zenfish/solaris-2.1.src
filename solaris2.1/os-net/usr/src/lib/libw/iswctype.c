/*	Copyright (c) 1986 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	This module was created for NLS on Nov 02 '87		*/


/*
 * Copyright (c) 1991 Sun Microsystems Inc.
 */

#ident	"@(#)iswctype.c	1.4	92/07/14 SMI"


/*
 *	_iswctype(c,x) returns true if 'c' is classified x
 */

#include <ctype.h>
#include <stdlib.h>
#include <widec.h>
#include <wctype.h>
#define	_mbyte	_ctype[520]	

extern	int	_lflag;
extern	struct	_wctype *_wcptr[];
 

unsigned
_iswctype(c,x)
register wchar_t c;
register int	x;
{
	register int	s;

	if (_lflag == 0)
		if( _loadtab() < 0)
			return (0);
	if (iscodeset1(c))
		s=0;
	else if (iscodeset2(c))
		s=1;
	else if (iscodeset3(c))
		s=2;
	else
		return(0);

	c = c & ~WCHAR_CSMASK;

	if (_wcptr[s] == 0 || _wcptr[s]->index == 0 ||
	    c < _wcptr[s]->tmin || c > _wcptr[s]->tmax)
		return(0);
	return(x & _wcptr[s]->type[_wcptr[s]->index[c-_wcptr[s]->tmin]]);
}


#pragma weak iswalpha = _iswalpha
int
_iswalpha(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _U|_L));
	else
		return (isalpha(c));
}

#pragma weak iswupper = _iswupper
int
_iswupper(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _U));
	else
		return (isupper(c));
}

#pragma weak iswlower = _iswlower
int
_iswlower(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _L));
	else
		return (islower(c));
}


#pragma weak iswdigit = _iswdigit
int
_iswdigit(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _N));
	else
		return (isdigit(c));
}

#pragma weak iswxdigit = _iswxdigit
int
_iswxdigit(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _X));
	else
		return (isxdigit(c));
}

#pragma weak iswalnum = _iswalnum
int
_iswalnum(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _U|_L|_N));
	else
		return (isalnum(c));
}

#pragma weak iswspace = _iswspace
int
_iswspace(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _S));
	else
		return (isspace(c));
}

#pragma weak iswpunct = _iswpunct
int
_iswpunct(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _P));
	else
		return (ispunct(c));
}

#pragma weak iswprint = _iswprint
int
_iswprint(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c,
		    _P|_U|_L|_N|_B|_E1|_E2|_E3|_E4|_E5|_E6));
	else
		return (isprint(c));
}

#pragma weak iswgraph = _iswgraph
int
_iswgraph(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c,
		    _P|_U|_L|_N|_E1|_E2|_E3|_E4|_E5|_E6));
	else
		return (isgraph(c));
}

#pragma weak iswcntrl = _iswcntrl
int
_iswcntrl(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _C));
	else
		return (iscntrl(c));
}

/*
 *	Note that iswascii() is still implemented as a macro
 *	#pragma weak iswascii = _iswascii
 *	int
 *	_iswascii(wint_t c)
 *	{
 *		return (isascii(c));
 *	}
 */

#pragma weak isphonogram = _isphonogram
int
_isphonogram(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _E1));
	else
		return (0);
}

#pragma weak isideogram = _isideogram
int
_isideogram(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _E2));
	else
		return (0);
}

#pragma weak isenglish = _isenglish
int
_isenglish(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _E3));
	else
		return (0);
}

#pragma weak isnumber = _isnumber
int
_isnumber(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _E4));
	else
		return (0);
}

#pragma weak isspecial = _isspecial
int
_isspecial(wint_t c)
{
	if (c > 127)
		return (_iswctype((wchar_t) c, _E5));
	else
		return (0);
}
