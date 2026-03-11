#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)convdup.c 1.12 92/07/15";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL_NOTICE 
 *	file for terms of the license.
 */

#ifdef OW_I18N
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xview_private/i18n_impl.h>
#include <xview/pkg.h>
#include <xview/xv_error.h>

Xv_private_data Display *xv_default_display;


Xv_private wchar_t *
_xv_mbstowcsdup(mbs)
     char	*mbs;
{
	int	 n;
	wchar_t	*wcs;

	if (mbs == NULL)
	    return NULL;

	n = strlen(mbs) + 1;
	wcs = xv_alloc_n(wchar_t, n);
	mbstowcs(wcs, mbs, n);

	return wcs;
}


Xv_private char *
_xv_wcstombsdup(wcs)
    wchar_t	*wcs;
{
	int	 n;
	char	*mbs;

	if (wcs == NULL)
		return NULL;

	n = (wslen(wcs) * MB_CUR_MAX) + 1;
	mbs = xv_malloc (n);
	wcstombs(mbs, wcs, n);

	return mbs;
}


/*
 * FIX_ME_R5: Since X11R5 Xlib provide XwcTextListToTextProperty
 * functionality, ctctowcs and wcstocts should be removed from XView
 * source as well following dup functions.
 */
Xv_private wchar_t *
_xv_ctstowcsdup(cts)
    char	*cts;
{
	int	 n;
	wchar_t	*wcs;

	if (cts == NULL)
	    return NULL;

	n = strlen(cts) + 1;
	wcs = xv_alloc_n(wchar_t, n);
	ctstowcs(wcs, cts, n);

	return wcs;
}


Xv_private char *
_xv_wcstoctsdup(wcs)
wchar_t		*wcs;
{
	XTextProperty	 xtextprops;
	int		 ret;
	wchar_t		*list[2];

	list[0] = wcs;
	list[1] = NULL;
	ret = XwcTextListToTextProperty(xv_default_display, list, 1,
					XCompoundTextStyle, &xtextprops);
	switch(ret) {
	case XNoMemory:
	case XLocaleNotSupported:
	case XConverterNotFound:
		/*
		 * FIX_ME_R5: This is temporary, should be gives more
		 * meaningfull message with XV_MSG.
		 */
		xv_error(NULL, ERROR_STRING,
			 "Compound text conversion failed", NULL);
		break;
	}

	/*
	 * FIX_ME: xtextprops.value should freeed by "XFree", not
	 * xv_free.
	 */
	return (char *) xtextprops.value;
}
#endif /* OW_I18N */
