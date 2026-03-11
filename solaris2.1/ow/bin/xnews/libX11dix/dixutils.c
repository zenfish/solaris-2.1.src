#ident "@(#)dixutils.c	24.17 92/09/05 LIBX11DIX SMI"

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



/***********************************************************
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

******************************************************************/

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <ctype.h>
#include <palloc/palloc.h>
#include <ndbm.h>

#include <X11/X.h>
#include <X11/Xmd.h>

#include <NeWS/PostScript.h>

#include <X11server/misc.h>
#include <X11server/X11.h>
#include <X11server/dixstruct.h>
#include <X11server/pixmapstr.h>
#include <X11server/windowstr.h>
#include <X11server/osstruct.h>
#include <X11server/cache.h>

#define	XK_LATIN1
#include <X11/keysymdef.h>

void	CopyISOLatin1Lowered();


#define HALFMONTH_MS		((unsigned long) 1 << 31)
#define FULLMONTH_MS		((unsigned long)0xffffffff)

#define MilliSecsToServerTime(st, ms)                   \
    (st)->wsec = (ms) / 1000;                           \
    (st)->fsec = 1000 * ((ms) - ((st)->wsec * 1000));


TimeStamp
ClientTimeToServerTime(c)
    register unsigned long c;
{
    register unsigned long currentTimeMS;
    register unsigned long msdiff;
    register unsigned long wsec;
    register unsigned long fsec;
    TimeStamp tsdiff;
    TimeStamp ret;

#ifdef DEBUG	/* REMIND: temporary performance monitor hack */
static gtcount, ltcount, eqcount;
#endif

    if (c == CurrentTime) {
        ret = currentTime;
        ret.fuzzycmp = 1;
        return ret;
    }
    
    wsec = currentTime.wsec;
    fsec = currentTime.fsec / 1000;

    currentTimeMS = wsec * 1000 + fsec;

    if (c > currentTimeMS) {
#ifdef DEBUG
    ++gtcount;
#endif
	msdiff = (unsigned long)c - currentTimeMS;
	ret.wsec = wsec;
	ret.fsec = 1000 * fsec;
	ret.fuzzycmp = 0;

	if (msdiff > HALFMONTH_MS) {
		/* Client time in past, but wrapped from overflow. */
	    MilliSecsToServerTime(&tsdiff, FULLMONTH_MS - msdiff);
	    ret =  SubTimeStamps(&ret, &tsdiff);
	    ret.fuzzycmp = 1;
	    return ret;
	}

		/* Client time in the future */
        MilliSecsToServerTime(&tsdiff, msdiff);
	ret = AddTimeStamps(&ret, &tsdiff);
	ret.fuzzycmp = 1;
	return ret;
    }

    if (c < currentTimeMS) {
#ifdef DEBUG
    ++ltcount;
#endif
	msdiff = currentTimeMS - (unsigned long)c; 
	ret.wsec = wsec;
	ret.fsec = 1000 * fsec;
	ret.fuzzycmp = 0;

	if (msdiff > HALFMONTH_MS) {
		/* Client time in future, but wrapped from overflow. */
	    MilliSecsToServerTime(&tsdiff, FULLMONTH_MS - msdiff);
	    ret = AddTimeStamps(&ret, &tsdiff);
	    ret.fuzzycmp = 1;
	    return ret;
	}
		/* Client time in the past */
        MilliSecsToServerTime(&tsdiff, msdiff);
	ret = SubTimeStamps(&ret, &tsdiff);
	ret.fuzzycmp = 1;
	return ret;
    }

#ifdef DEBUG
    ++eqcount;
#endif

    ret = currentTime;
    ret.fuzzycmp = 1;
    return ret;
}



REF
LookupWindow(rid, client)
    XID rid;
    ClientPtr client;
{
    REF Win;

    client->errorValue = rid;
    if(rid == INVALID)
	return NULLREF;

    if (client->lastDrawableID == rid) {
        REF draw;

	draw = client->lastDrawable;
        if (xcs_type(draw) != DRAWABLE_PIXMAP)
            return(client->lastDrawable);
        return NULLREF;
    }
    Win = REFLookupIDByType(rid, RT_WINDOW);
    return Win;
}


REF
LookupDrawable(rid, client)
    XID rid;
    ClientPtr client;
{
    REF draw;

    if(rid == INVALID)
	return NULLREF;

    if (client->lastDrawableID == rid) {
	return(client->lastDrawable);
    }
    draw = REFLookupIDByClass(rid, RC_DRAWABLE);
    if (is_ref_zero(draw) || xcs_type(draw) == UNDRAWABLE_WINDOW)
        return(NULLREF);
    return(draw);		
}

/*
 * If mode == SetModeInsert, include Win in client's save set.
 * If mode == SetModeDelete, remove Win from client's save set.
 * client is not allowed to be null for Insert.
 * Null client for Delete means delete Win from all clients' save sets.
 */

int
AlterSaveSetForClient(client, Win, mode)
    ClientPtr   	client;
    REF 		Win;
    unsigned 		mode;
{
    REF *pTmp;
    int j;
    int numnow;

    /* 
     * Null client for Delete is used to mean  delete Win from all clients'
     * save sets. Changed rest of the server to use DeleteWindowFromAnySaveSet 
     * directly but leaving this in for backward compatibility, just in case.
     */

    if (!client && mode == SetModeDelete) {
       (void)DeleteWindowFromAnySaveSet(Win);  /* Recursion */
       return(Success);    
    }    
    numnow = client->numSaved;
    j = 0;
    if (numnow) {
	pTmp = client->saveSet;
	while ((j < numnow) && (!equal_ref(pTmp[j], Win)))
	    j++;
    }
    if (mode == SetModeInsert) {
	if (j < numnow)         /* duplicate */
	   return(Success);
	numnow++;
	pTmp = (REF *)xrealloc(client->saveSet, sizeof(REF) * numnow);
	if (!pTmp)
	    return(BadAlloc);
	incref(Win);
	client->saveSet = pTmp;
       	client->numSaved = numnow;
	client->saveSet[numnow - 1] = Win;
	return(Success);
    }
    else if ((mode == SetModeDelete) && (j < numnow)) {
	while (j < numnow-1) {
           pTmp[j] = pTmp[j+1];
	   j++;
	}
	numnow--;
        if (numnow) {
    	    pTmp = (REF *)xrealloc(client->saveSet, sizeof(REF) * numnow);
	    if (pTmp)
		client->saveSet = pTmp;
	}
        else {
            xfree(client->saveSet);
	    client->saveSet = (REF *)NULL;
	}
	decref(Win);
	client->numSaved = numnow;
	return(Success);
    }
    return(Success);
}

DeleteWindowFromAnySaveSet(Win)
    REF Win;
{
     int i;
     ClientPtr client;
    
    for (i = 0; i < currentMaxClients; i++) {    
	client = clients[i];
	if (client && client->numSaved)
	    (void)AlterSaveSetForClient(client, Win, SetModeDelete);
    }
}

static DBM *
open_rgb_db ()

{
	DBM 		*rgb_dbm;
	extern char 	*getenv();
	extern char 	*openwinhome;
	char		*rgbdb;
	char		*rgbname = "rgb";
	int		alloced = 0;

	/* $OPENWINHOME is required */
	if (!openwinhome) {
		osi_server_message(MESSAGE_WARNING, "OPENWINHOME not set in environment\nCannot open color name database\n");
		return 0;
	}

	/* environment variable override */
	if (rgbdb = getenv("RGB_DB")) 
		rgb_dbm = dbm_open(rgbdb, 0, 0);
	else {

		/* otherwise try to get from $OPENWINHOME/lib */
	        rgbdb = (char *)ALLOCATE_LOCAL(strlen(openwinhome) +
				strlen(rgbname) + 6);
		alloced = 1;
		strcpy(rgbdb, openwinhome);
		strcat(rgbdb, "/lib/");
		strcat(rgbdb, rgbname);	
		rgb_dbm = dbm_open(rgbdb, 0, 0);
	}
	
	if (!rgb_dbm) 
		osi_server_message(MESSAGE_WARNING, "Couldn't open color name database '%s'\n", rgbdb);

	if (alloced) 
		DEALLOCATE_LOCAL(rgbdb);

	return rgb_dbm;
}

/*
** Reads the color name database in from rgb.{pag,dir} and
** loads the values into the postscript dict /ColorDict.
*/
static struct object ColorDict_obj;

void
initialize_colordict ()

{
	DBM 	*rgb_dbm = open_rgb_db();
	datum	key, dbent;
	DICT	*cdict;
	struct object color_obj;
	
	if (!rgb_dbm)
		return;

	/* 
	** create the color dictionary 
	** Note: 5000 is a magic ("big") number.  It's the upper bound on
	** the number of elements.  The normal expected number is ~1000.
	*/
	cdict = (DICT *) new_composite(NO_POOL, &ColorDict_obj, dictionary_type, 
			5000, (char *)NULL);
	set_typed_object(&color_obj, color_type);
	for (key = dbm_firstkey(rgb_dbm); 
	     key.dptr !=  NULL;  
	     key = dbm_nextkey(rgb_dbm)) {
		RGB rgb;
		char	*color_name;

		/* lookup in database */
		dbent = dbm_fetch(rgb_dbm, key);
		assert(dbent.dptr);

		/* fill color object */
		xnewscopy((char *)&rgb, dbent.dptr, sizeof rgb);
#define F(s) ((char)(((s)>>8)&0xff))
		color_obj.value.color.pcolor.type = 0;
		color_obj.value.color.pcolor.red = F(rgb.red);
		color_obj.value.color.pcolor.green = F(rgb.green);
		color_obj.value.color.pcolor.blue = F(rgb.blue);
#undef F
		/* stuff in dictionary */
		color_name = (char *) ALLOCATE_LOCAL(key.dsize+1);
		strncpy(color_name, key.dptr, key.dsize);
		*(color_name+key.dsize) = '\0';
		define_object_in_dictionary(new_name_from_str(color_name),
			color_obj, cdict, NULL);
		DEALLOCATE_LOCAL(color_name);
	}		

	/* no longer need dbm database */
	dbm_close(rgb_dbm);
}

/* color lookup stuff */
extern DICT	*FontDirectory;

static DICT	*color_dict;
extern DICT	*system_dictionary;

/*
 * init color dict
 */
OsInit()
{
	register struct object	*colordict_obj;

	color_dict = dict_of(getref(&ColorDict_obj));

	/* 
	** Note: need to incref otherwise an undef from the NeWS side
	** might turn this into a dangling ptr!
	*/
	object_incref(&ColorDict_obj);

}

dno_ps_colordict(NeWSPackage)
    DICT *NeWSPackage;
{
    define_object_in_dictionary(new_name_from_str("ColorDict"), 
	ColorDict_obj, NeWSPackage, NULL);
}
	

/*
 * look up a color
 */
/* ARGSUSED */
OsLookupColor(screen, name, len, pred, pgreen, pblue)
    int		screen;
    char	*name;
    CARD16	len;
    unsigned short	*pred, *pgreen, *pblue;
{
	register int	i;
	struct object	*color_obj;
	char		*lowername;

	if (color_dict == (DICT *) 0)
		return 0;

	lowername = (char *) ALLOCATE_LOCAL(len + 1);
	if (!lowername)
		return 0;
	CopyISOLatin1Lowered((unsigned char *) lowername, 
		(unsigned char *) name, (int) len);

        color_obj = FindObjectInDict(
		new_name_from_buf(lowername, len), color_dict);

	if (color_obj != 0
		&& color_obj->type == color_type
			&& color_obj->value.color.pcolor.type == 0) {
		*pred = color_obj->value.color.pcolor.red * (0xffff/0xff);
		*pgreen = color_obj->value.color.pcolor.green * (0xffff/0xff);
		*pblue = color_obj->value.color.pcolor.blue * (0xffff/0xff);
		DEALLOCATE_LOCAL(lowername);
		return 1;
	}

	DEALLOCATE_LOCAL(lowername);
	return 0;
}

/*
 * font access stuff 
 */

void
FreeFontRecord(pFP)
    FontPathPtr	pFP;
{
int	i;

    for (i = 0; i < pFP->npaths; i++)
	pfree(pFP->paths[i]);
    if (pFP->paths)
	pfree(pFP->paths);
    if (pFP->length)
	pfree(pFP->length);
    pfree(pFP);
}



/*
 * NOTE: the following  mess is seriously routine dependent.  its split
 * out this way for maintainability, since the two routines that use
 * it can't work with it as a function
 */
#define	FONTDICTWALK							\
    /* walk through the font dictionary */				\
    for (i= 0; i < (int)FontDirectory->size; i++) {			\
									\
	if (IsRefDict(FontDirectory)) {					\
	    fkwd = (struct object *)					\
		&FontDirectory->objects.refdict[i].key;			\
	}								\
	else {								\
	    fkwd = &FontDirectory->objects.genericdict[i].key;		\
	}								\
	/* keywords are font names */					\
	if (fkwd->type == name_type)	{				\
	    struct name_data *kwd;					\
	    kwd = (struct name_data *) entity_addr(*fkwd);		\
	    /* make the name NULL terminated */				\
	    (void) strncpy((char *)foo, kwd->name, (int) kwd->namelen);	\
	    foo[kwd->namelen] = '\0';					\
									\
	    /* skip all upper case names, since they will always have	\
	     * lowercase versions */					\
	    for (j = 0; j < (int)kwd->namelen; j++)			\
		if (isupper(foo[j]))					\
		    goto next_one;


/*
 * find the regex match of a given fontname by tromping through
 * the fontdict
 */

unsigned char	*
matchfontname(fname)
    unsigned char	*fname;
{
    struct	object	*fkwd;
    int		i, j;
    char	foo[512];
    unsigned char	*retname = (unsigned char *) NULL;

	FONTDICTWALK;

	    if (Match((char *) fname, (char *)foo))	{
		retname = (unsigned char *)
		    palloc(current_pool, kwd->namelen + 1);
		strcpy((char *)retname, (char *)foo);
		break;
	    }
next_one:
	continue;
	}
    }
    return retname;
}

int Substitute(pattern, pxlsz, pntsz, resx, resy, avgwd)
unsigned char *pattern;
int pxlsz, pntsz, resx, resy, avgwd;
{
    unsigned char *n, *z, zname[512];
    int dashes = 0;
    char pxlstr[10], pntstr[10], resxstr[10], resystr[10], avgwdstr[10];      
    int pxlstrlen, pntstrlen, resxstrlen, resystrlen, avgwdstrlen;

    /* Replace values in scalable fields back to original value. Returns
     * the changes name and the increase in size used in realloc.
     */
    z = zname;
    n = pattern;
    pxlstrlen =  pntstrlen = resxstrlen = resystrlen = avgwdstrlen = 0;
    if (pxlsz) { sprintf(pxlstr, "%d",pxlsz); pxlstrlen = strlen(pxlstr); }
    if (pntsz) { sprintf(pntstr, "%d",pntsz); pntstrlen = strlen(pntstr); }
    if (resx) { sprintf(resxstr, "%d",resx); resxstrlen = strlen(resxstr); }
    if (resy) { sprintf(resystr, "%d",resy); resystrlen = strlen(resystr); }
    if (avgwd) { sprintf(pxlstr, "%d",avgwd); avgwdstrlen = strlen(avgwdstr); }

    while (*n != '\0') {
      *z = *n;
        if (*n == '-') {
            z++; n++;               /* skip dash */
            dashes++;
            if (dashes == 7) {
               if (pxlsz) {
                      int l=0;
                      while (l < strlen(pxlstr)) *z++ = pxlstr[l++];
                  n++;
                }
            } else if (dashes == 8) {
                if (pntsz) {
                      int l=0;
                      while (l < pntstrlen) *z++ = pntstr[l++];
                  n++;
                 }
            } else if (dashes == 9) {
                if (resx) {
                      int l=0;
                      while (l < resxstrlen) *z++ = resxstr[l++];
                  n++;
                 }
            } else if (dashes == 10) {
                if (resy) {
                      int l=0;
                      while (l < resystrlen) *z++ = resystr[l++];
                  n++;
                 }
            } else if (dashes == 12) {
                if (avgwd) {
                      int l=0;
                      while (l < avgwdstrlen) *z++ = avgwdstr[l++];
                  n++;
                 }
              }
       } else      {
            z++; n++;
       }
    }
    *z = '\0';
    strcpy(pattern, zname);
    return(pxlstrlen+pntstrlen+resxstrlen+resystrlen+avgwdstrlen);
}

ReplaceScalableFields(pattern, pxlsz, pntsz, resx, resy, avgwd)
unsigned char *pattern;
int *pxlsz, *pntsz, *resx, *resy, *avgwd;
{
    unsigned char *n, *z, *zname;
    int dashes = 0;
      /* Replace scalable fields: POINT_SIZE, PIXEL_SIZE, RESOLUTION_X,
       * RESOLUTION_Y, and AVERAGE_WIDTH with 0. Remember the original values
       * of these fields, if different from "*". Return pattern.
       */
    zname = z = (unsigned char *) ALLOCATE_LOCAL(strlen(pattern) << 1);
    n = pattern;
    while (*n != '\0') {
      *z = *n;
        if (*n == '-') {
            z++; n++;               /* skip dash */
            dashes++;
            if (dashes == 7) {
               while (isdigit(*n)) {
                  *pxlsz = *pxlsz * 10 + *n - '0';
                  n++;
                }
               if (*n == '*') n++; 
             *z++ = '0';
            } else if (dashes == 8) {
                while (isdigit(*n)) {
                   *pntsz = *pntsz * 10 + *n - '0';
                   n++;
                 }
                 if (*n == '*') n++; 
               *z++ = '0';
            } else if (dashes == 9) {
                 while (isdigit(*n)) {
                    *resx = *resx * 10 + *n - '0';
                    n++;
                 }
                 if (*n == '*') n++; 
               *z++ = '0';
            } else if (dashes == 10) {
                 while (isdigit(*n)) {
                    *resy = *resy * 10 + *n - '0';
                    n++;
                 }
                 if (*n == '*') n++; 
               *z++ = '0';
             } else if (dashes == 12) {
                 while (isdigit(*n)) {
                    *avgwd = *avgwd * 10 + *n - '0';
                    n++;
                 }
                 if (*n == '*') n++; 
               *z++ = '0';
           }
       } else      {
            z++; n++;
       }
    }
    *z = '\0';
    strcpy(pattern, zname);
}


/*******************************************************************
 *  ExpandFontPathPattern
 *
 *	Returns a FontPathPtr with at most max-names, of names of fonts
 *      matching
 *	the pattern.  The pattern should use the ASCII encoding, and
 *      upper/lower case does not matter.  In the pattern, the '?' character
 *	(octal value 77) will match any single character, and the character '*'
 *	(octal value 52) will match any number of characters.  The return
 *	names are in lower case.
 *
 *      Used only by protocol request ListFonts
 *******************************************************************/

/*
 * since we can theoretically return any font in any scale, the scale
 * as part of the name becomes meaningless, and is ignored by the code 
 * below.
 */

FontPathPtr
ExpandFontNamePattern(pool, lenpat, countedPattern, maxNames)
    Pool	*pool;
    int		lenpat;
    char	*countedPattern;
    int		maxNames;
{
    register char	*pattern;
    register int	i, j, num_paths;
    register FontPathPtr	fpr, foos;
    register struct	object	*fkwd;
    char	foo[512];
    int pxlsz, pntsz, resx, resy, avgwd;
    int scalableChecked = 0;
    int extra;


    if (!(fpr = (FontPathPtr)palloc(pool, sizeof(FontPathRec))))
	return ((FontPathPtr)NULL);
    fpr->npaths = num_paths = 0;
    fpr->length = (int *)NULL;
    fpr->paths = (char **)NULL;

    /*
     * make a pattern which is guaranteed NULL-terminated
     */
    pattern = (char *) ALLOCATE_LOCAL(lenpat + 1);
    CopyISOLatin1Lowered((unsigned char *) pattern, 
	(unsigned char *) countedPattern, (int) lenpat);

    while (1) {
    /*
     * for each prefix in the font path list
     */
	FONTDICTWALK;

	    /* this version doesn't extend the scale */
	    if (Match(pattern, foo))	{
		fpr->length = (int *) prealloc(fpr->length,
			(num_paths+1)*sizeof(int));
		fpr->paths = (char **) prealloc(fpr->paths,
			(num_paths+1)*sizeof(char *));
                if (scalableChecked) 
                      /* We are matching with scalable fields set to zero and
                       * a match was found. Replace the fields with orig values 
                       */
                       extra = Substitute(foo, pxlsz, pntsz, resx, resy, avgwd);
                else 
                       extra = 0;
		fpr->length[num_paths] = kwd->namelen + 1 + extra;
		fpr->paths[num_paths] = (char *) 
			palloc(pool, kwd->namelen + 1 + extra);
		(void) strcpy(fpr->paths[num_paths], foo);
		num_paths = ++fpr->npaths;
		}

	    if (fpr->npaths >= maxNames)
		break;
	    }
next_one:
		continue;
	}
      if (num_paths || scalableChecked) break;
      /* no match found. Now replace the scalable fields with 0 and try again */
              pxlsz = pntsz = resx = resy = avgwd = 0;
              ReplaceScalableFields(pattern, &pxlsz, &pntsz, &resx, &resy, &avgwd);
      scalableChecked = 1;
    } /* while */
    /* clean up */
    DEALLOCATE_LOCAL(pattern);
    return fpr;
}


int
Match(pat, string)
    register char	*pat;
    register char	*string;
{
    for (; *pat != '\0'; pat++, string++)
    {
        if (*pat == XK_asterisk)
	{
	    pat++;
	    if (*pat == '\0')
		return TRUE;
	    while (!Match(pat, string))
	    {
		if (*string++ == '\0') 
		    return FALSE;
	    }
	    return TRUE;
	}
        else if (*string == '\0')
            return FALSE;
	else if ((*pat != XK_question) && (*pat != *string))
	    return FALSE;
    }
    return (*string == '\0');
}

/*
 * ISO Latin-1 case conversion routine
 *
 * this routine always null-terminates the result, so
 * beware of too-small buffers
 */

void
CopyISOLatin1Lowered(dest, source, length)
    register unsigned char *dest, *source;
    int length;
{
    register int i;

    for (i = 0; i < length; i++, source++, dest++)
    {
	if ((*source >= XK_A) && (*source <= XK_Z))
	    *dest = *source + (XK_a - XK_A);
	else if ((*source >= XK_Agrave) && (*source <= XK_Odiaeresis))
	    *dest = *source + (XK_agrave - XK_Agrave);
	else if ((*source >= XK_Ooblique) && (*source <= XK_Thorn))
	    *dest = *source + (XK_oslash - XK_Ooblique);
	else
	    *dest = *source;
    }
    *dest = '\0';
}
