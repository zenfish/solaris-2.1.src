
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_info_file.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_errs.h"
#include "instb_extern.h"
#include "instb_strings.h"


/*
 * parse_cat_line
 *
 * 1. Searches through the info file for category lines and the name line
 * 	- adds name info to the application information.
 * 2. Parses category line treating ","
 * as the terminator of a particular category
 * 3. For each category identified, check if the category exists
 *	if category does not exist, add it - add_cat()
 * 4. add the application to the category - add_app_to_cat()
 *
 * Input parameters:
 * aindex - index of application in array Apps
 */
parse_cat_line(aindex)
APP_INDEX	aindex;
{
	extern FILE *fopen();
	int i, j;
	int cindex;
	char instring[2 * INSTB_INFO_LINELENGTH];
	char teststring[INSTB_INFO_LINELENGTH + 1];
	char catlist[MAX_CATS_PERAPPL][MAXCHAR + 1];
	int len;

	strcpy(instring, Cad);
	strncat(instring, INSTB_SLASH_STRING, MAXPATHLEN - strlen(instring));
	strncat(instring, Apps[aindex].dirname, MAXPATHLEN - strlen(instring));
	strncat(instring, INSTB_SLASH_STRING, MAXPATHLEN - strlen(instring));
	strncat(instring, INSTB_INFO_FILE, MAXPATHLEN - strlen(instring));

	i = 0;
	if (Use_toc == 0) {
		if((Gfptr = fopen(instring, "r")) == NULL) {
#ifdef DEBUG
		perror("parse_cat_line: open of info file");
#endif DEBUG
			display_error(INSTB_FILE_ERROR);
			return(INSTB_NOTOK);
		}
	}
	while(fgets(instring, 2 * INSTB_INFO_LINELENGTH, Gfptr) != NULL) {
		len = strlen(instring);
		if (instring[len - 1] == INSTB_NEWLINE)
			instring[len - 1] = NULL;
		else {
		/*
		 * This line is too long
		/* Need to clear away bogus characters at end of line, then
		 * go on to the next line
		 * Read till we get to EOF or to NEWLINE
		 */
			while (fgets(instring,  2 * INSTB_INFO_LINELENGTH,
			    Gfptr) != NULL) {
				len = strlen(instring);
				if (instring[len -1] == INSTB_NEWLINE)
					break;
			}
		}
		/* Get type field */
		if((cindex = getfield(teststring, instring, 0,
		    (char) INSTB_FIELDSEPARATOR, INSTB_INFO_LINELENGTH)) < 0)
			continue;

		if(LINE_IS_NAME(teststring)) {
			/* Got a product name line. Grab the name */
			getfield(Apps[aindex].name, instring,
			    cindex, (char) NULL, MAXCHAR);
			Apps[aindex].name[MAXCHAR] = NULL;
		}
		else if(LINE_IS_ICONFILE(teststring)) {
			/*
			 * Got an icon file name line
			 * Grab the remainder of the line
			 */
			cindex = getfield(teststring, instring,
			    cindex, (char) INSTB_FIELDSEPARATOR, MAXPATHLEN);
			if (teststring[0] != INSTB_SLASH_CHAR) {
				strcpy(Apps[aindex].icon, Cad);
				strncat(Apps[aindex].icon, INSTB_SLASH_STRING, MAXPATHLEN - strlen(Apps[aindex].icon));
				strncat(Apps[aindex].icon, Apps[aindex].dirname, MAXPATHLEN - strlen(Apps[aindex].icon));
				strncat(Apps[aindex].icon, INSTB_SLASH_STRING, MAXPATHLEN - strlen(Apps[aindex].icon));
				strncat(Apps[aindex].icon, teststring, MAXPATHLEN - strlen(Apps[aindex].icon));
			}
			else {
				strcpy(Apps[aindex].icon, teststring);
			}
			Apps[aindex].icon[MAXPATHLEN] = NULL;
			if (check_read(Apps[aindex].icon) != INSTB_OK) {
				Apps[aindex].icon[0] = NULL;
			}
			if (Apps[aindex].icon[0] != NULL) {
				getfield(teststring, instring, cindex,
				    (char) NULL, MAXPATHLEN);
				if (strcmp(teststring, INSTB_ICON_X11) == 0)
					Apps[aindex].icontype = INSTB_X11;
				else
					Apps[aindex].icontype = INSTB_PIXRECT;
			}
			
		}

		else if(LINE_IS_CATEGORY(teststring)) {
			if(i == (MAX_CATS_PERAPPL - 1)) {
				continue;
			}
			/* Got a product category line. Grab them */
			while((cindex = getfield(&(catlist[i][0]),
				    instring, cindex, (char) INSTB_COMMA,
				    MAX_CATEGORY_CHAR)) >= 0) {
#ifdef SVR4
				if((int)strlen(&(catlist[i][0])) > 0) {
#else
				if(strlen(&(catlist[i][0])) > 0) {
#endif
					i++;
				}
				if(i == (MAX_CATS_PERAPPL - 1)) {
					break;
				}
			}
		}
		else if (LINE_IS_ENDOFPRODUCT(teststring)) {
			if(Use_toc != 0) {
				break;
			}
			continue;
		}
	}
	if (Use_toc == 0) {
		fclose(Gfptr);
	}
	/*
	 * At this point, we should have a name string and a set of categories
	 * If the name string is NULL, place the dirname in the name string
	 */
	if(strlen(Apps[aindex].name) == 0)
		strcpy(Apps[aindex].name, Apps[aindex].dirname);
	set_name_width(aindex);

	/*
	 * Now add each of the categories to the list of categories
	 */
	for(j = 0; j < i; j++) {
		if((cindex = add_cat(catlist[j])) < 0)
			break;
		add_app_to_cat(aindex, cindex);
	}
	return(INSTB_OK);
}
		
/*
 * parse_dir_line
 */
parse_dir_line(dirname)
char *dirname;
{
	extern FILE *fopen();
	int i, j;
	int cindex;
	int len;
	char instring[2 * INSTB_INFO_LINELENGTH];
	char teststring[INSTB_INFO_LINELENGTH + 1];

	i = 0;
	if(fgets(instring, 2 * INSTB_INFO_LINELENGTH, Gfptr) != NULL) {
		len = strlen(instring);
		if (instring[len - 1] == INSTB_NEWLINE)
			instring[len - 1] = NULL;
		else {
		/*
		 * This line is too long
		/* Need to clear away bogus characters at end of line, then
		 * go on to the next line
		 * Read till we get to EOF or to NEWLINE
		 */
			while (fgets(instring,  2 * INSTB_INFO_LINELENGTH,
			    Gfptr) != NULL) {
				len = strlen(instring);
				if (instring[len -1] == INSTB_NEWLINE)
					break;
			}
		}
		/* Get type field */
		if((cindex = getfield(teststring, instring, 0,
		    (char) INSTB_FIELDSEPARATOR, INSTB_INFO_LINELENGTH)) < 0)
			Gfptr;

		if(LINE_IS_DIRECTORY(teststring)) {
			/* Got a product name line. Grab the name */
			if ((cindex = getfield(dirname, instring,
			    cindex, (char) NULL, MAXCHAR)) < 0)
				exit(1);

			return(INSTB_OK);
		}
		else
			exit(1);
	}
	return(INSTB_NOTOK);
}

/*
 *
 * parse_info_curapp
 *
 * Takes as input
 * a pointer to the structure associated with the current application
 *
 * Parses each line from the file except the category and name lines
 * and adds the information to the application structure.
 *
 */
parse_info_curapp(cptr)
CURAPP	*cptr;
{
	int numtext, numinst, numrun;
	extern FILE *fopen();
	int i, j;
	int cindex;
	char instring[2 * INSTB_INFO_LINELENGTH];
	char teststring[INSTB_INFO_LINELENGTH + 1];
	char catlist[MAX_CATS_PERAPPL][MAXCHAR + 1];
	char archstring[INSTB_INFO_LINELENGTH + 1];
	FILE *fp;
	int len;

	strcpy(instring, Cad);
	strncat(instring, INSTB_SLASH_STRING, MAXPATHLEN - strlen(instring));
	strncat(instring, Apps[Curapp.index].dirname,
	    MAXPATHLEN - strlen(instring));
	strncat(instring, INSTB_SLASH_STRING, MAXPATHLEN - strlen(instring));
	strncat(instring, INSTB_INFO_FILE, MAXPATHLEN - strlen(instring));

	numtext = numinst = numrun = 0;
	if((fp = fopen(instring, "r")) == NULL) {
#ifdef DEBUG
		perror("parse_cat_line: open of info file");
#endif DEBUG
		display_error(INSTB_FILE_ERROR);
		return(INSTB_NOTOK);
	}
	while(fgets(instring, 2 * INSTB_INFO_LINELENGTH, fp) != NULL) {
		len = strlen(instring);
		if (instring[len - 1] == INSTB_NEWLINE)
			instring[len - 1] = NULL;
		else {
		/*
		 * This line is obviously a bad one since it is too long.
		/* Need to clear away bogus characters at end of line, then
		 * go on to the next line
		 * Read till we get to EOF or to NEWLINE
		 */
			while (fgets(instring, 2 * INSTB_INFO_LINELENGTH,
			    fp) != NULL) {
				len = strlen(instring);
				if (instring[len -1] == INSTB_NEWLINE)
					break;
			}
			continue;
		}
		/* Get type field */
		if((cindex = getfield(teststring, instring,
		    0, (char) INSTB_FIELDSEPARATOR, INSTB_INFO_LINELENGTH)) < 0)
			continue;

		if(LINE_IS_VERSION(teststring)) {
			/*
			 * Got a version line.
			 * Grab the remainder of the line
			 */
			getfield(cptr->version, instring,
			    cindex, (char) NULL, MAX_VS_CHAR);
			cptr->version[MAX_VS_CHAR] = NULL;
		}
		else if(LINE_IS_COMPANY(teststring)) {
			/*
			 * Got a company name line.
			 * Grab the remainder of the line
			 */
			getfield(cptr->company, instring,
			    cindex, (char) NULL, MAX_CO_CHAR);
			cptr->company[MAX_CO_CHAR] = NULL;
		}
		else if(LINE_IS_OS(teststring)) {
			/*
			 * Got an os required line
			 * Grab the remainder of the line
			 */
			getfield(teststring, instring,
			    cindex, (char) NULL, MAX_OS_CHAR);
			if (strlen(cptr->osrequired) != 0) {
				strcat(cptr->osrequired, INSTB_COMMA_STRING);
			}
			len = strlen(cptr->osrequired);
			strncat(cptr->osrequired, teststring,
			    MAX_OS_CHAR - len);
		}
		else if(LINE_IS_INSTFILE(teststring)) {
			/*
			 * Got an installation file line
			 * Grab the remainder of the line
			 */
			if(numinst < NUMINSTALL) {
				cindex = addinstall(cptr, numinst, instring, cindex);
				if (cindex == INSTB_OK)
					numinst++;
			}
		}
		else if(LINE_IS_RUNFILE(teststring)) {
			/*
			 * Got an installation file line
			 * Grab the remainder of the line
			 */
			if(numrun < NUMRUN) {
				cindex = addrun(cptr, numrun, instring, cindex);
				if (cindex == INSTB_OK)
					numrun++;
			}
		}
		else if(LINE_IS_TEXTFILE(teststring)) {
			/*
			 * Got an installation file line
			 * Grab the remainder of the line
			 */
			if(numtext < NUMTEXT) {
				cindex = addtext(cptr, numtext,
				     instring, cindex);
				if (cindex == INSTB_OK)
					numtext++;
			}
		}
		else if (LINE_IS_ARCH(teststring)) {
				
			/* Got an architecture line */
			while((cindex = getfield(teststring,
				    instring, cindex, (char) INSTB_COMMA,
				    INSTB_INFO_LINELENGTH)) >= 0) {
				if(strlen(teststring) == 0) {
					break;
				}
				/* We have an architecture */
				for (j = 0, i = 0;
				    teststring[i] != NULL; i++) {
					if(isupper(teststring[i])) {
						archstring[j] =
						    tolower(teststring[i]);
						j++;
					}
					else if(islower(teststring[i]) ||
					    isdigit(teststring[i])) {
						archstring[j] = teststring[i];
						j++;
					}
				}
				archstring[j] = NULL;
				if(strcmp(archstring, INSTB_SUN4_ARCH) == 0)
					cptr->arch |= INSTB_SUN4;
				else if(strcmp(archstring,
				    INSTB_SUN4C_ARCH) == 0)
					cptr->arch |= INSTB_SUN4C;
				else if(strcmp(archstring,
				    INSTB_SUN4M_ARCH) == 0)
					cptr->arch |= INSTB_SUN4M;
				else if(strcmp(archstring, INSTB_SUN3_ARCH)
				    == 0)
					cptr->arch |= INSTB_SUN3;
				else if(strcmp(archstring, INSTB_SUN3X_ARCH)
				    == 0)
					cptr->arch |= INSTB_SUN3X;
			}
		}
	}
	fclose(fp);
	return(INSTB_OK);
}

/*
 * getfield()
 * Used to parse a field from the info file
 *
 * Takes as input a pointer to the line from the +info file, a starting index
 * into that line, the separator, and the maximum field size
 * Returns the parsed field in the first parameter, and as the return
 * code, the index of the next character in the line from the +info file
 * after the separator
 *
 * Truncates the field if it is too large
 * Strips white space off of end of field
 */
getfield(outstring, instring, index, separator, fsize)
char *outstring;
char *instring;
int  index;
char separator;
int fsize;
{

	int i;
	char	off_escape;
	char	found_escape;

	if (separator == INSTB_ESCAPE_CHAR)
		off_escape = 1;
	else
		off_escape = 0;
	found_escape = 0;
	if(instring[index] == NULL) {
		outstring[0] = NULL;
		return(-1);
	}
	if((index = parsewhitespace(instring, index)) < 0){
		outstring[0] = NULL;
		return(-1);
	}
	for(i = 0; ((found_escape == 1) || (instring[index] != separator))
	    && (instring[index] != NULL); index++) {
		if (i < fsize) {
			outstring[i] = instring[index];
			/*
			 * Check if we have an escape char, and if escaping
			 * is turned on.
			 * Must check if we've currently found -
			 * the second escape is used as a real char.
			 * If we have an escape char, don't increment outstring
			 * index.
			 * It will simply overwrite next time around.
			 */
			if ((off_escape == 0) && (found_escape == 0) && 
			    (instring[index] == INSTB_ESCAPE_CHAR)) {
				found_escape = 1;
			}
			else {
				i++;
				found_escape = 0;
			}
		}
	}
	outstring[i] = NULL;
	if((instring[index] == separator) && (separator != NULL))
		index++;
	/*
	 * Strip off trailing blanks
	 */
	for(i = strlen(outstring); (outstring[i - 1] == INSTB_BLANK) ||
	    (outstring[i -1] == INSTB_TAB); i--)
			;
	outstring[i] = NULL;

	return(index);
}

/*
 * parsewhitespace()
 *
 * Parses away white space from an input line
 *
 * Takes as input the input string and an index into the string
 *
 * Returns: the index to the first non-whitespace character after the specified
 * index
 *	-1 if the end of the string is reached
 */
parsewhitespace(instring, index)
char *instring;
int  index;
{

	/*
	 * Search for non blank character in line
	 */
	for(; (instring[index] == INSTB_BLANK) ||
	    (instring[index] == INSTB_TAB) ; index++)
		;

	if(instring[index] == NULL)
		index = -1;

	return(index);
}
/*
 * Add data from a line of type E to the Curapp data
 */
addrun(cptr, numrun, instring, cindex)
CURAPP	*cptr;
int numrun;
char	*instring;
int	cindex;
{
	char savename[MAXPATHLEN];
	char teststring[2];

	if((cindex = getfield(savename,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR, MAXPATHLEN)) < 0)
		return(INSTB_NOTOK);
	if(strlen(savename) == 0)
			return(INSTB_NOTOK);
	/*
	 * Relative path name handling
	 */
	if (savename[0] != INSTB_SLASH_CHAR) {
		strcpy(cptr->runlist[numrun].name, Cad);
		strncat(cptr->runlist[numrun].name, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(cptr->runlist[numrun].name));
		strncat(cptr->runlist[numrun].name, Apps[Curapp.index].dirname,
		     MAXPATHLEN - strlen(cptr->runlist[numrun].name));
		strncat(cptr->runlist[numrun].name, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(cptr->runlist[numrun].name));
		strncat(cptr->runlist[numrun].name, savename, MAXPATHLEN -
		    strlen(cptr->runlist[numrun].name));
	}
	else {
		strcpy(cptr->runlist[numrun].name, savename);
	}
	if((cindex = getfield(cptr->runlist[numrun].menuname,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR,
	    MENUNAMELENGTH)) < 0) {
		strncpy(cptr->runlist[numrun].menuname, 
		    cptr->runlist[numrun].name,
		    MENUNAMELENGTH);
		cptr->runlist[numrun].rollingdemo = 
		    INSTB_AD;
		cptr->runlist[numrun].commandargs[0]
		    = NULL;
		return(INSTB_OK);
	}
	if(strlen(cptr->runlist[numrun].name) == 0) {
		strncpy(cptr->runlist[numrun].menuname, 
		    cptr->runlist[numrun].name, MENUNAMELENGTH);
	}
	if((cindex = getfield(teststring,
	   instring, cindex, (char) INSTB_FIELDSEPARATOR, 2)) < 0) {
		cptr->runlist[numrun].rollingdemo = INSTB_AD;
		cptr->runlist[numrun].commandargs[0] = NULL;
		return(INSTB_OK);
	}
	if(strcmp(teststring, INSTB_ROLLINGDEMO) == 0)
		cptr->runlist[numrun].rollingdemo = INSTB_RD;
	else
		cptr->runlist[numrun].rollingdemo = INSTB_AD;
	if((cindex = getfield(cptr->runlist[numrun].commandargs,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR,
	    COMMANDARGLEN)) < 0) {
		cptr->runlist[numrun].commandargs[0] = NULL;
	}
	return(INSTB_OK);
}
/*
 * Add data from a line of type I to the Curapp data
 */
addinstall(cptr, numinst, instring, cindex)
CURAPP	*cptr;
int numinst;
char	*instring;
int	cindex;
{
	char savename[MAXPATHLEN];
	char teststring[2];
	if((cindex = parsewhitespace(instring, cindex)) < 0) {
		return(-1);
	}
	if((cindex = getfield(savename,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR, MAXPATHLEN)) < 0)
		return(-1);
	if(strlen(savename) == 0)
		return(-1);
	/* Handle relative and absolute path values in this field */
	if (savename[0] != INSTB_SLASH_CHAR) {
		strcpy(cptr->instlist[numinst].name, Cad);
		strncat(cptr->instlist[numinst].name, INSTB_SLASH_STRING, 
		    MAXPATHLEN - strlen(cptr->instlist[numinst].name));
		strncat(cptr->instlist[numinst].name,
		    Apps[Curapp.index].dirname, MAXPATHLEN -
		    strlen(cptr->instlist[numinst].name));
		strncat(cptr->instlist[numinst].name, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(cptr->instlist[numinst].name));
		strncat(cptr->instlist[numinst].name, savename,
		    MAXPATHLEN - strlen(cptr->instlist[numinst].name));
	}
	else {
		strcpy(cptr->instlist[numinst].name, savename);
	}
	if((cindex = getfield(cptr->instlist[numinst].menuname,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR,
	    MENUNAMELENGTH)) < 0) {
		strncpy(cptr->instlist[numinst].menuname, 
		    cptr->instlist[numinst].name, MENUNAMELENGTH);
		cptr->instlist[numinst].useshelltool = INSTB_US;
		return(INSTB_OK);
	}
	if(strlen(cptr->instlist[numinst].name) == 0) {
		strncpy(cptr->instlist[numinst].menuname, 
		    cptr->instlist[numinst].name, MENUNAMELENGTH);
	}
	if((cindex = getfield(teststring,
	   instring, cindex, (char) INSTB_FIELDSEPARATOR, 2)) < 0) {
		cptr->instlist[numinst].useshelltool = INSTB_US;
		return(INSTB_OK);
	}
	if(strcmp(teststring, INSTB_NOSHELLTOOL) == 0)
		cptr->instlist[numinst].useshelltool = INSTB_NS;
	else
		cptr->instlist[numinst].useshelltool = INSTB_US;
	return(INSTB_OK);
}
/*
 * Add data from a line of type T to the Curapp data
 */
addtext(cptr, numtext, instring, cindex)
CURAPP	*cptr;
int numtext;
char	*instring;
int	cindex;
{
	char savename[MAXPATHLEN];
	char teststring[2];

	if((cindex = getfield(savename,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR, MAXPATHLEN)) < 0)
		return(-1);
	if(strlen(savename) == 0)
		return(-1);
	if (savename[0] != INSTB_SLASH_CHAR) {
		strcpy(cptr->textlist[numtext].name, Cad);
		strncat(cptr->textlist[numtext].name, INSTB_SLASH_STRING, 
		    MAXPATHLEN - strlen(cptr->textlist[numtext].name));
		strncat(cptr->textlist[numtext].name,
		    Apps[Curapp.index].dirname, MAXPATHLEN -
		    strlen(cptr->textlist[numtext].name));
		strncat(cptr->textlist[numtext].name, INSTB_SLASH_STRING,
		    MAXPATHLEN - strlen(cptr->textlist[numtext].name));
		strncat(cptr->textlist[numtext].name, savename,
		    MAXPATHLEN - strlen(cptr->textlist[numtext].name));
	}
	else {
		strcpy(cptr->textlist[numtext].name, savename);
	}
	if((cindex = getfield(cptr->textlist[numtext].menuname,
	    instring, cindex, (char) INSTB_FIELDSEPARATOR,
	    MENUNAMELENGTH)) < 0) {
		strncpy(cptr->textlist[numtext].menuname, 
		    cptr->textlist[numtext].name,
		    MENUNAMELENGTH);
		cptr->textlist[numtext].type = INSTB_AT;
		return(INSTB_OK);
	}
	if(strlen(cptr->textlist[numtext].name) == 0) {
		strncpy(cptr->textlist[numtext].menuname, 
		    cptr->textlist[numtext].name,
		    MENUNAMELENGTH);
	}
	if((cindex = getfield(teststring,
	    instring, cindex, INSTB_FIELDSEPARATOR, 2)) < 0) {
		cptr->textlist[numtext].type = INSTB_AT;
		return(INSTB_OK);
	}
	if(strcmp(teststring, INSTB_POSTSCRIPTTEXT) == 0)
		cptr->textlist[numtext].type = INSTB_PT;
	else
		cptr->textlist[numtext].type = INSTB_AT;
	return(INSTB_OK);
}
