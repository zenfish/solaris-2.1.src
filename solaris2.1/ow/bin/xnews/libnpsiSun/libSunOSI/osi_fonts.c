#ident "@(#)osi_fonts.c	1.10 92/07/30 LIBSUNOSI SMI"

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



#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <stdio.h>
#include <string.h>

#include <X11/X.h>
#include <X11server/dixstruct.h>
#include <X11server/dix.h>
#include <nucleus/dictionary.h>

#ifndef MAXPATHLEN
#define MAXPATHLEN	1024
#endif

/*
**	osfonts.c: utilities to support fontpath and font aliases.
*/

extern	struct		object	new_name_from_str();

extern	unsigned	char	*FontPath;
extern	unsigned	char	*defaultFontPath;
extern	DICT			*FontDirectory;

unsigned char *
GetFontPath()
{
    return(FontPath);
}

int
SetDefaultFontPath()
{
    register unsigned char *start, *end;
    register int  result;
    unsigned char dirName[MAXPATHLEN];
    unsigned char *fontpath;
    extern char *openwinhome;
    extern char *osi_getenv();

    if (defaultFontPath) {
	if (FontPath)
	    pfree(FontPath);
        FontPath = (unsigned char *) palloc(NO_POOL,
		   strlen((char *)defaultFontPath) + 1);
        (void)sprintf((char *)FontPath, "%s", defaultFontPath);
    } else if (fontpath = (unsigned char *) osi_getenv("FONTPATH")) {
        FontPath = (unsigned char *) palloc(NO_POOL,
		   strlen((char *)fontpath) + 1);
        (void)sprintf((char *)FontPath, "%s", fontpath);
        defaultFontPath = (unsigned char *) palloc(NO_POOL,
		   strlen((char *)fontpath) + 1);
        (void)sprintf((char *)defaultFontPath, "%s", fontpath);
    } else {
        FontPath = (unsigned char *)palloc(NO_POOL, strlen(openwinhome)+11);
        (void)sprintf((char *)FontPath, "%s/lib/fonts", openwinhome);
        defaultFontPath = 
		(unsigned char *)palloc(NO_POOL, strlen(openwinhome)+11);
        (void)sprintf((char *)defaultFontPath, "%s/lib/fonts", openwinhome);
    }

    start = FontPath;
    for(;;) {
	end = start;
        while ((*end != ':') && (*end != '\0'))
	    end++;
	strncpy((char *)dirName, (char *)start, end - start);
	dirName[end - start] = '\0';
	result = process_families_list(dirName);
	if (result != Success) 
	    return result;
	if (*end == '\0')
	    break;
	start = end + 1;
    }
    return Success;
}

int
SetFontPath(npaths, countedStrings)
    long npaths;
    unsigned char *countedStrings;
{
    register unsigned char *buffer, *buf;
    register int  i, len, maxlen, result;
    char dirName[MAXPATHLEN];

    /* Protocol says empty list restores the default path */
    if (npaths == 0) {
	clean_font_directory();
        return(SetDefaultFontPath());
    }
    
    /* Sum the size of each of the path elements. */
    buf = countedStrings;
    for (i = 0; i < npaths; i++) {
	len = (int)(*buf++);
	buf += len;
    }
    maxlen = buf - countedStrings;

    /* Allocate a new buffer for the path and copy it over. */
    buffer = (unsigned char *)palloc(NO_POOL, maxlen);
    if (!buffer) {
	return BadAlloc;
    }
    xnewscopy((char *)buffer, (char *)countedStrings + 1, maxlen - 1);

    clean_font_directory();

    /* Process each of the path elements. */
    len = (int)(*countedStrings);
    buf = buffer;
    for (i = 0; i < npaths; i++) {
        xnewscopy(dirName, (char *)buf, len);
	dirName[len] = '\0';
	result = process_families_list(dirName);
	if (result != Success) {
	    pfree(buffer);
	    return result;
	}
        buf += len;
        len = (int)(*buf);
	/* Separate path components with ':'s */
	*buf++ = ':';
    }
    *--buf = '\0';

    /* Reset FontPath global */
    pfree(FontPath);
    FontPath = buffer;
    return Success;
}

int
clean_font_directory()
{
    register int count;
    DictEnumState es;
    struct object key, value;
    PSFONT psfont;

    /* Delete all but type-3 (user-defined) fonts from FontDirectory */
    /* We need to make multiple passes through the dictionary because */
    /* deleting objects causes them to be rehashed, which sometimes moves */
    /* an object from in front of where we are "foralling" to behind */
    /* where we are "foralling".  This code finishes when all but the
    /* user-defined fonts have been deleted. */
    do {
	count = 0;
        es = DictEnumInit(FontDirectory);
        while(DictEnumNext(&key, &value, &es)) {
	    if(value.type == psfont_type) {
	        psfont = (PSFONT) entity_addr(value);
	        if (psfont->pad1 >> 5) {
		    count++;
		    continue;
		}
	    }
	    DeleteObjectFromDict(key, FontDirectory);
        }
    } while ((int)FontDirectory->used > count);

}

int
process_families_list(dir)
unsigned char *dir;
{
    struct object name1, name2;
    struct object *obj1;
    unsigned char str1[MAXPATHLEN], str2[MAXPATHLEN];
    unsigned char filename[MAXPATHLEN];
    unsigned char *buf, *line;
    FILE *fp;
    register int advance;
    enum error_type err;

    sprintf((char *)filename, "%s/Families.list", dir);
    if((fp=fopen((char *)filename, "r")) == (FILE *)NULL)
	return Success;

    buf = (unsigned char *)palloc(NO_POOL, MAXPATHLEN);
    while(!feof(fp)) {
	line = buf;
	fgets((char *)line, MAXPATHLEN, fp);

        /* Permit leading white space */
        while(isspace(*line))
	    line++;

        /* Comment */
        if(*line == '%')
	    continue;		

        /* Parse key */
        if (!(advance = extract_string(line, str1)))
	    continue;		/* silent failure */
	line += advance;
        while(isspace(*line))
	    line++;

        /* Parse value */
        if (!(advance = extract_string(line, str2)))
	    continue;		/* silent failure */
	line += advance;
        while(isspace(*line))
	    line++;
	
        if(strncmp((char *)line, "_FontDirectoryFAM", 17) == 0) {
	    /* if str1 unknown in FontDirectory, */
	    /* define str1 to have the value of the pathname in filename */
	    name1 = new_name_from_str(str1);
	    obj1 = FindObjectInDict(name1, FontDirectory);
	    if(!obj1) {
	        sprintf((char *)filename, "%s%s", dir, str2);
	        if(!new_composite(NO_POOL, &name2, string_type,
			strlen((char *)filename), filename)) {
		    pfree(buf);
		    return BadAlloc;
	        }
	        err = define_object_in_dictionary(name1, name2, FontDirectory,
		                            (ENTITY *) 0);
	        if (err == VMerror_error_code) {
		    pfree(buf);
		    return BadAlloc;
	        }
	    }
        } else if(strncmp((char *)line, "_FontDirectorySYN", 17) == 0) {
	    /* if str1 unknown in FontDirectory, define str1 to be str2 */
	    name1 = new_name_from_str(str1);
	    obj1 = FindObjectInDict(name1, FontDirectory);
	    if(!obj1) {
	        name2 = new_name_from_str(str2);
		err = define_object_in_dictionary(name1, name2, FontDirectory,
		      (ENTITY *) 0);
	        if (err == VMerror_error_code) {
		    pfree(buf);
		    return BadAlloc;
	        }
	    }
        } 
    }
    fclose(fp);
    pfree(buf);

    return Success;
}

static int
extract_string(src, string)
unsigned char *src;
unsigned char *string;
{
    register unsigned char *start = src + 1;

    /* Strings may be enclosed by ()'s or by / and white space. */
    if(*src == '(') {
	while((*src != ')') && (*src != NULL))
	    src++;
    } else if (*src == '/') {
	while(!isspace(*src))
	    src++;
    } else
        return 0;
    xnewscopy((char *)string, (char *)start, src - start);
    string[src - start] = '\0';

    return src - start + 2;
}

