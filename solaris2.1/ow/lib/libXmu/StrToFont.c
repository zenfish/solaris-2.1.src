/*
 * $XConsortium: StrToFont.c,v 1.6 90/06/15 10:23:06 kit Exp $
 *
 * Copyright 1990 Massachusetts Institute of Technology
 *
 * Permission to use, copy, modify, distribute, and sell this software and its
 * documentation for any purpose is hereby granted without fee, provided that
 * the above copyright notice appear in all copies and that both that
 * copyright notice and this permission notice appear in supporting
 * documentation, and that the name of M.I.T. not be used in advertising or
 * publicity pertaining to distribution of the software without specific,
 * written prior permission.  M.I.T. makes no representations about the
 * suitability of this software for any purpose.  It is provided "as is"
 * without express or implied warranty.
 *
 * M.I.T. DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING ALL
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL M.I.T.
 * BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN 
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 * 
 * Simple String to FontStruct converter that doesn't exit and allows caller
 * to indicate whether or not to use defaults.
 */

#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <X11/Xmu/Converters.h>


/*ARGSUSED*/
static void _fetch_display_arg (widget, size, value)
    Widget widget;
    Cardinal *size;
    XrmValue* value;
{
    value->size = sizeof(Display*);
    value->addr = (caddr_t) &DisplayOfScreen(XtScreenOfObject(widget));
}

/* ARGSUSED */
static void _free_fontstruct (app, toVal, closure, args, num_args)
    XtAppContext app;
    XrmValuePtr toVal;
    XtPointer   closure;        /* unused */
    XrmValuePtr args;
    Cardinal    *num_args;
{
    Display *display;
    if (*num_args != 1)
     XtAppErrorMsg(app,
		   "wrong parameters","freeFontStruct","XtToolkitError",
		   "Free FontStruct requires display argument",
		   (String *) NULL, (Cardinal *)NULL);

    display = *(Display**)args[0].addr;
    XFreeFont( display, *(XFontStruct**)toVal->addr );
}

#define done(type, value, ret) \
        {                                                       \
            if (toVal->addr != NULL) {                          \
                if (toVal->size < sizeof(type)) {               \
                    toVal->size = sizeof(type);                 \
                    return False;                               \
                }                                               \
                *(type*)(toVal->addr) = (value);                \
            }                                                   \
            else {                                              \
                static type static_val;                         \
                static_val = (value);                           \
                toVal->addr = (XtPointer)&static_val;           \
            }                                                   \
            toVal->size = sizeof(type);                         \
            return (ret);                                       \
        }

/*ARGSUSED*/
Boolean
XmuCvtStringToFontStruct (dpy, args, num_args, fromVal, toVal, closure_ret)
    Display*    dpy;
    XrmValuePtr args;
    Cardinal    *num_args;
    XrmValuePtr fromVal;
    XrmValuePtr toVal;
    XtPointer   *closure_ret;
{
    XFontStruct *f = NULL;
    Display *display;
    Boolean trydefaults;
    XrmName xrm_name[2];
    XrmClass xrm_class[2];
    XrmRepresentation rep_type;
    XrmValue value;
    static XrmQuark qString, qFont, qFontStruct;
    static XrmQuark qxtDefaultFont, qXtDefaultFont;
    static Boolean havequarks = FALSE;

    if (*num_args != 2)
     XtAppErrorMsg (XtDisplayToApplicationContext(dpy), "wrong parameters",
		    "cvtStringToFontStruct", "XtToolkitError",
		    "String to font conversion needs display argument",
		    (String *) NULL, (Cardinal *)NULL);

    if (!havequarks) {
	/*
	 * stupid hack to get around shared library bug in SunOS 4.0 (leaving
	 * the the XtQ symbols unresolved prevents non-Xt programs from 
	 * linking).
	 */
	qString = XrmStringToQuark (XtRString);
	qFont = XrmStringToQuark (XtRFont);
	qFontStruct = XrmStringToQuark (XtRFontStruct);
	qxtDefaultFont = XrmStringToQuark ("xtDefaultFont");
	qXtDefaultFont = XrmStringToQuark ("XtDefaultFont");
	havequarks = TRUE;
    }

    /*
     * parse converter arguments
     */
    display = *(Display **)args[0].addr;
    trydefaults = *(Boolean *)args[1].addr;

    /*
     * see if there is an explicit font to convert; if bad name and not 
     * allowing defaults, then just return
     */
    if (XmuCompareISOLatin1 ((String)fromVal->addr, XtDefaultFont) != 0) {
	f = XLoadQueryFont(display, (char *)fromVal->addr);
	if (f) goto Done;
	XtDisplayStringConversionWarning (dpy, (char *)fromVal->addr,
					  "FontStruct");
	if (!trydefaults) goto Done;
    }
    else
	trydefaults = TRUE;	/* If we are looking for XtDefaultFont
				   the we should try for a default. */

    /*
     * try to resolve the XtDefaultFont
     */
    xrm_name[0] = qxtDefaultFont;
    xrm_name[1] = NULL;
    xrm_class[0] = qXtDefaultFont;
    xrm_class[1] = NULL;
    if (XrmQGetResource(XtDatabase(dpy), xrm_name, xrm_class, 
			&rep_type, &value)) {
	if (rep_type == qString) {
	    /*
	     * got the name, try to open it
	     */
	    f = XLoadQueryFont (display, (char*)value.addr);
	    if (f) {
		goto Done;
	    } else {
		XtDisplayStringConversionWarning (dpy, (char*)value.addr,
						  "FontStruct");
	    }
	} else if (rep_type == qFont) {
	    f = XQueryFont(dpy, *(Font*)value.addr );
	    if (f) goto Done;
	} else if (rep_type == qFontStruct) {
	    f = (XFontStruct*)value.addr;
	    goto Done;
	}
    }
    if (!trydefaults) goto Done;

    /*
     * try an ISO Latin1 font in a nice size (should really do XListFonts, 
     * but Xt does this...)
     */
    f = XLoadQueryFont(dpy,"-*-*-*-R-*-*-*-120-*-*-*-*-ISO8859-1");

  Done:
    done (XFontStruct *, f, (f != NULL));
}


#if NeedFunctionPrototypes
void XmuSetStringToFontStructConverter (Boolean trydefaults)
#else
void XmuSetStringToFontStructConverter (trydefaults)
    Boolean trydefaults;
#endif
{
    static XtConvertArgRec cargs[] = {
	{ XtProcedureArg, (XtPointer) _fetch_display_arg, 0 },
	{ XtImmediate, (XtPointer) NULL, sizeof(Boolean) },
    };

    cargs[1].address_id = (XtPointer) trydefaults;
    XtSetTypeConverter (XtRString, XtRFontStruct, XmuCvtStringToFontStruct,
			cargs, XtNumber(cargs), XtCacheByDisplay, 
			_free_fontstruct);

}
