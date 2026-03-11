#ident "@(#)fonts.c	24.12 92/09/01 LIBX11DIX SMI"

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



/************************************************************************
Copyright 1987 by Digital Equipment Corporation, Maynard, Massachusetts,
and the Massachusetts Institute of Technology, Cambridge, Massachusetts.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation, and that the names of Digital or MIT not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.

DIGITAL DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
DIGITAL BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.

************************************************************************/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <stdio.h>
#include <ctype.h>

#define NEED_REPLIES
#define USHRT_MAX 65535

#include <cscript/cscript.h>

#include <palloc/palloc.h>
#include <NeWS/PostScript.h>
#include <X11/X.h>
#include <X11/Xmd.h>
#include <X11/Xproto.h>
#include <X11server/dixfontstr.h>
#include <X11server/resource.h>
#include <X11server/osstruct.h>
#include <X11server/dix.h>
#include <X11server/cursorstr.h>
#include <X11server/misc.h>
#include <X11server/opaque.h>

extern REF  defaultFont;

extern void cs_getxcharinfo();
extern void cs_getxfontprops();
extern void cs_getxfontinfo();
extern void CopyISOLatin1Lowered();
extern unsigned char	*matchfontname();


/*
 * adding RT_FONT prevents conflict with default cursor font
 */
SetDefaultFont(defaultfontname)
    char       *defaultfontname;
{
    REF         pf;

    pf = OpenFont((unsigned) strlen(defaultfontname), defaultfontname);
    if (is_ref_zero(pf))
	return FALSE;

    assert(refcount_of(pf) > 0);/* fontdict refers to it */
    incref(pf);
    if (!AddREFResource(FakeClientID(0), RT_FONT, pf))
	return FALSE;
    defaultFont = pf;
    return TRUE;
}

/*
 * load font
 */
REF
OpenFont(lenfname, pfilename)
    CARD16      lenfname;
    char       *pfilename;
{
    REF         pfont, psref;
    extern REF	ps_findfont();
    unsigned char *rawfname, *fname = (unsigned char *) NULL;
    char       *encoding_string = NULL;

    rawfname = (unsigned char *) ALLOCATE_LOCAL(lenfname + 1);
    CopyISOLatin1Lowered(rawfname, pfilename, lenfname);
    pfont = NULLREF;

    fname = matchfontname(rawfname);
    if (fname == NULL)	{
	/*
	 * see if this is a scalable font.  replace the POINT_SIZE
	 * and PIXEL_SIZE with 0's and search again, and if we score,
	 * pass in the name with the proper pixel/point size in it.
	 */
	int	points = 0, pixels = 0;
	int	xres = 0, yres = 0;
	int	dashes = 0;
	unsigned char	*n, *zname, *z;
	RMATRIX	matrix;

	zname = z = (unsigned char *) ALLOCATE_LOCAL(lenfname << 1);
	n = rawfname;
	while (*n != '\0')	{
	    *z = *n;
	    if (*n == '-')	{
	        z++; n++;		/* skip dash */
		dashes++;
		if (dashes == 7)	{
		    while (isdigit(*n))	{
		        pixels = pixels * 10 + *n - '0';
			n++;
		    }
		    *z++ = '0';
	        } else if (dashes == 8)	{
		    while (isdigit(*n))	{
		        points = points * 10 + *n - '0';
			n++;
		    }
		    *z++ = '0';
		} else if (dashes == 9)	{
		    while (isdigit(*n))	{
		        xres = xres * 10 + *n - '0';
			n++;
		    }
		    *z++ = '0';
		} else if (dashes == 10)	{
		    while (isdigit(*n))	{
		        yres = yres * 10 + *n - '0';
			n++;
		    }
		    *z++ = '0';
		}
	    } else	{
		z++; n++;
	    }
	}
	*z = '\0';
	if (fname = matchfontname(zname))	{
	    float	pts;
	    pts = (points != 0) ? points/10.0 : pixels;
	    /* default resolution to 72, so points == pixels */
	    psref = ps_findfont((char *)fname, (int) strlen(fname));
	    if (is_ref_zero(psref)) {
    		DEALLOCATE_LOCAL(rawfname);
	        DEALLOCATE_LOCAL(zname);
	        pfree(fname);
	        decref(psref);
		return NULLREF;
	    }
	    matrix[0][0] = (xres == 0) ? pts : pts *xres /72.0;
	    matrix[1][1] = (yres == 0) ? -pts : -pts *yres /72.0;
	    matrix[0][1] = matrix[1][0] = matrix[2][0] = matrix[2][1] = 0.0;
	    pfont = cs_makefont(psref, matrix);
	    decref(psref);
	    DEALLOCATE_LOCAL(zname);
	}

    } else	{
	pfont = cs_findfont((char *)fname, (int) strlen(fname), 0);
	/* REMIND -- add in resolution adjustment */
    }
    if (is_ref_zero(pfont))	{
	/* try the original in case its a NeWSish name with a scale */
	pfont = cs_findfont((char *)rawfname, (int) lenfname, 0);
    }
    /*
     * set up the proper encoding.  we assume that its tacked onto the
     * end (LFD convention), so we try that.  if we don't find anything
     * that matches in our encoding directory, than we just leave it alone.
     *
     * the encoding is expected to be the string -<encoding>-<version>
     *
     * the name can't be in LFD format if fname is null.
     */
    if (!is_ref_zero(pfont)) {
	struct object	encoding;
	struct object	oldfont;
	struct object	newfont;
	struct psfont	*psfont;
	unsigned short	*findremap();
	clear_object(&encoding);
	if (fname) {
	    int         dashes = 0;
	    /* walk up from the end to pull out the encoding vector */
	    encoding_string = (char *) fname + strlen(fname) - 1;
	    while (encoding_string >= (char *) fname) {
		if (*encoding_string == '-' && ++dashes == 2) {
		    encoding = get_name_from_buf(encoding_string + 1,
					       strlen(encoding_string + 1));
		    break;
		}
		encoding_string--;
	    }
    	    pfree(fname);
	}

	/*
	 * we came out of the above with either an LFD encoding, random
	 * wierdness (foo-bar), or the fname.  any of these are
	 * sufficient to try to find an encoding
	 */
	set_object_from_ref(&oldfont, pfont);
	psfont = (PSFONT) entity_addr(pfont);
	if (encoding.type == null_type) {
	    static struct object ISOLatin1Keyword;
	    static struct object LatinMap;
	    if (ISOLatin1Keyword.type == null_type)
		ISOLatin1Keyword = new_name_from_str("ISO-Latin-1");
	    if (LatinMap.type == null_type) {
		register struct object *o;
		extern DICT *ExternalEncodingDirectory;
		o = FindObjectInDict(new_name_from_str("latin"),
					      ExternalEncodingDirectory);
		if (o)
		    LatinMap = *o;
	    }
	    if (equal_object(&LatinMap,
		    &((FONTFAMILY) entity_addr(psfont->family))->encoding.array))
		encoding = ISOLatin1Keyword;
	}
	/*
	 * we may well have found a keyword that has nothing to do with
	 * an encoding, but so what -- encodefont will blow later
	 */
	if (encodefont(&oldfont, &encoding, &newfont))	{
	    decref(pfont);
	    pfont = getref(&newfont);
	    psfont = (PSFONT) entity_addr(pfont);
	} else	{
	    /* some form of failure -- maybe a warning, but for now nothing */
#ifdef DEBUG
	    fprintf(stderr,"encodefont of encoding %s failed:\n",
		    encoding_string);
	    fprintf(stderr,"font was %s\n",rawfname);
#endif
	}
	/*
	 * Try to produce a 16-bit remap vector for the font.
	 * This will leave the font alone unless it is a 16-bit Row font.
	 */
	psfont->remap = findremap(psfont, &encoding);
    }
    DEALLOCATE_LOCAL(rawfname);
    return pfont;
}


void
QueryFont(pf, pr, nprotoxcistructs)
    REF         pf;
    xQueryFontReply *pr;	/* caller must allocate this storage */
    int         nprotoxcistructs;
{
    XFONT_INFO  fInfo;

    assert(refcount_of(pf) >= 1);
    cs_getxfontinfo(pf, &fInfo);
    /* pr->length set in dispatch */
    pr->minCharOrByte2 = fInfo.minCharOrByte2;
    pr->defaultChar = fInfo.defaultChar;
    pr->maxCharOrByte2 = fInfo.maxCharOrByte2;
    pr->drawDirection = fInfo.drawDirection;
    pr->allCharsExist = fInfo.allCharsExist;
    pr->minByte1 = fInfo.minByte1;
    pr->maxByte1 = fInfo.maxByte1;

/* REMIND - this is a hack to get NeWS fonts working.  may not be necessary
 * later.. */
    pr->fontAscent = abs(fInfo.fontAscent);
    pr->fontDescent = abs(fInfo.fontDescent);

/* REMIND GACK!!  this would be a lot cleaner if i could cast things.. */
/* SHOULD BE:
    pr->minBounds = fInfo.minBounds;
    pr->maxBounds = fInfo.maxBounds;
*/
    xnewscopy((char *) &(pr->minBounds), (char *) &(fInfo.minBounds),
	  sizeof(xCharInfo));
    xnewscopy((char *) &(pr->maxBounds), (char *) &(fInfo.maxBounds),
	  sizeof(xCharInfo));

    pr->nFontProps = fInfo.nFontProps;
    pr->nCharInfos = nprotoxcistructs;

    cs_getxfontprops(pf, (XFONT_PROP *) (&pr[1]));

    /* want to fill in right after the properties */
    if (nprotoxcistructs > 0)	/* List w/ Info doesn't want chars */
	cs_getxcharinfo(pf,
	 (XCHAR_METRIC *) (((char *)&pr[1]) + (fInfo.nFontProps * sizeof(xFontProp))));
}
