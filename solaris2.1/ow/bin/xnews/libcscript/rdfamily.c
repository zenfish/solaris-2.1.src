#ident "@(#)rdfamily.c	24.9 92/01/31 LIBCSCRIPT SMI"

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


/*
 * Read a font family file
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <sys/types.h>
#include <sys/stat.h>
#include <ctype.h>
#include "cv_common.h"
#include <cscript/cs_psfont.h>
#include <string.h>
#include <palloc/memaccount.h>
#include <Core/misc.h>                  /* misc accounting types */

extern unsigned core_family;

extern struct fontfamily_opsvector bitmap_ops;

/*
 * cv_readfamily -
 * Returns REF that references a struct fontfamily.
 */
REF
cv_readfamily(name, key)
    char       *name;
    struct object *key;
{
    int         fd;
    struct stat st;
    register FONTFAMILY fam;
    REF         famref;
    REF         psfref;
    register    i;
    register struct cachedfont *f;
    char        dir[200];
    register char *s;
    register    size;
    extern REF	ResolveFamilyEncoding();
    extern struct fontfamily_opsvector folio_ops;
    extern REF	load_postscript_font();
#ifdef NEWSPLATE
    extern short IN_RECORDING_MODE;
#endif /* NEWSPLATE */

    (void) strcpy(dir, name);

    if (s = strrchr(dir, '/'))
	*s = 0;
    else
	(void) strcpy(dir, ".");

    i = strlen(name);
    if ((i >= 3 && strcmp(&name[i-3], ".ps") == 0)
		|| (i >= 4 && strcmp(&name[i-4], ".pfa") == 0)) {
	return load_postscript_font(name, i, key);
    }

    fd = open(name, 0);
    if (fd < 0)
	return NULLREF;

#ifdef FOLIO
    /* detect Folio fonts by the presence of the extension ".f3b" */
    if (i >= 4 && strcmp(&name[i-4], ".f3b") == 0) {
	char *folioname;
	struct foliohdr {
	    int         magic;
	    int         offset;
	    char        lf;
	    char        name[5000];
	}           foliohdr;
	static char EncodingName[100];
	register    j,
	            k,
	            fsize;
	register char *fs;
#ifdef NEWSPLATE
	foliofile :
#endif /* NEWSPLATE */
	j = read(fd, &foliohdr, sizeof foliohdr - 1);
	close(fd);
	if (j <= 0)
	    return NULLREF;
	((char *) &foliohdr)[j] = 0;
	EncodingName[0] = 0;
	for (fs = foliohdr.name; *fs; fs++)
	    if (*fs == '\n') {
		*fs = 0;
		if (strncmp(fs + 1, "ENCODING", 8) == 0) {
		    register char *dfs = EncodingName;
		    fs = fs + 9;
		    while (*fs == ' ' || *fs == '\t')
			fs++;
		    while (*fs > ' '
			   && dfs < &EncodingName[sizeof EncodingName - 1])
			*dfs++ = isupper(*fs) ? tolower(*fs++) : *fs++;
		    *dfs++ = 0;
		    break;
		}
	    }
	j = strlen(dir);
	if (s)
	    folioname = s + 1;
	else
	    folioname = name;
	i = strlen(folioname);
	k = strlen(foliohdr.name);
	fsize = sizeof(struct fontfamily) + i + j + k + 3;
	famref = pnew(NO_POOL, cs_fontfamily_type, (Unsgn32) fsize);
	fam = (FONTFAMILY) entity_addr(famref);

	fam->directory = (char *) fam + sizeof *fam;
	strcpy(fam->directory, dir);
	fam->FamilyName = fam->directory + j + 1;
	strcpy(fam->FamilyName, foliohdr.name);
	fam->FolioName = fam->FamilyName + k + 1;
	strcpy(fam->FolioName, folioname);
	fam->m.ops = &folio_ops;
	fam->printermatched = (struct cachedfont *) - 1;
	fam->encoding.name = EncodingName;
	if (!folio_check_font(fam)) {
	    pfree((char *) fam);
	    MA_destroy(core_family, cs_fontfamily_type,
				    (Unsgn32)(st.st_size + strlen(dir) + 1));
	    return (NULLREF);
	}
	return ResolveFamilyEncoding(famref, key);
    }
#endif
    if (fstat(fd, &st) < 0) {
	if (close(fd) < 0)
	    perror("close: cv_readfamily");
	return (NULLREF);
    }
    famref = pnew(NO_POOL, cs_fontfamily_type,
		  (Unsgn32) (st.st_size + strlen(dir) + 1));
    fam = (FONTFAMILY) entity_addr(famref);

    size = (int) st.st_size;
    s = (char *) fam;
    while (size > 0 && (i = read(fd, s, size)) > 0) {
	size -= i;
	s += i;
    }
    if (i < 0)
	perror("read: cv_readfamily");

    if (close(fd) < 0)
	perror("close: cv_readfamily");
    if (fam->m.magic != FONTFAMILYMAGIC) {
	pfree((char *) fam);
	MA_destroy(core_family, cs_fontfamily_type,
                                (Unsgn32)(st.st_size + strlen(dir) + 1));
	return (NULLREF);
    }
#define fixup(p) ((p) ? *(int *) &(p) += (int) fam : 0)
#ifdef NEWSPLATE /* we must not load any bitmap fonts at all */
    if (IN_RECORDING_MODE) {
	if (fam->FolioName) {
	    fixup(fam->FolioName);
	    strcat(dir,"/");
	    strcat(dir,fam->FolioName);
	    /* cleanup read-in information and load as .f3b file only */
	    pfree((char *) fam);
	    MA_destroy(core_family, cs_fontfamily_type,
		       (Unsgn32)(st.st_size + strlen(dir) + 1));
	    fd = open(dir, 0);
	    s = strrchr(dir,'/');
	    *s=0; /* separate dir and filename */
	    goto foliofile;
	} else {
	    pfree((char *) fam);
	    MA_destroy(core_family, cs_fontfamily_type,
		       (Unsgn32)(st.st_size + strlen(dir) + 1));
	    return (NULLREF);
	}
    } else { /* !NEWSPLATE or !IN_RECORDING_MODE */
#endif /* NEWSPLATE */
    fixup(fam->FamilyName);
    fixup(fam->FolioName);
    fixup(fam->encoding.name);
    if (fam->printermatched) {
	fixup(fam->printermatched);
	fixup(fam->printermatched->name);
    }
    fam->directory = ((char *) fam) + st.st_size;
    (void) strcpy(fam->directory, dir);
    for (i = 0; i < FONTTABLESIZE; i++)
	fixup(fam->table[i]);
    for (i = 0; i < FONTHASHSIZE; i++) {
	extern void floatfr_array();
	fixup(fam->hash[i]);
	for (f = fam->hash[i]; f; f = f->next) {
	    fixup(f->next);
	    fixup(f->name);
	    /*   
	     * The font matrix read in from a file is in fract format.
	     * It is stored internally as a float matrix.
	     * REMIND: This depends on sizeof(float) == sizeof(fract).
	     */
	    floatfr_array(f->matrix, sizeof(f->matrix)/sizeof(float));
	}
    }

#ifdef FOLIO
    if (fam->FolioName) {
	if (!folio_check_font(fam)) {
	    pfree((char *) fam);
	    MA_destroy(core_family, cs_fontfamily_type,
				    (Unsgn32)(st.st_size + strlen(dir) + 1));
	    return (NULLREF);
	}
	fam->m.ops = &folio_ops;
    } else
#endif
    fam->m.ops = &bitmap_ops;


    /*
     * Re-initialize the entity fields since we overwrote them reading in the
     * file.
     */
    init_entity(famref);

    return ResolveFamilyEncoding(famref, key);
#ifdef NEWSPLATE
    } /* else  from IN_RECORDING_MODE */
#endif /* NEWSPLATE */
}

