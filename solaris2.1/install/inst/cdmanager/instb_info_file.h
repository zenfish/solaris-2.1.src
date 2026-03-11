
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

#include <sys/stat.h>
/*
 * instb__info_file.h
 *
 * This header file contains information regarding the parsing of the info
 * file
 * The info file will consist of one or more lines with the form
 * <type1>:<path name>:<external name>:<modifier>
 * <type2>:<type2 field>
 *
 * Where type is
 * E for executable
 * T for text
 * I for installation
 * N for product name
 * V for product version
 * C for company
 * A for architecture
 * O for OS required
 * Y for category
 * B for Icon file
 *
 * path name is the relative path name, from the product directory,
 * including the file name
 * of the file from the product directory
 *
 * external name is the name that will appear on the browser menu
 *
 * Modifier will vary based on the file type
 * 
 * For executable, modifier will be
 * A for normal execution
 * R for rolling demo
 *
 * For text, modifier will be
 * A for simple ascii
 * P for postscript
 *
 * No modifiers appear necessary for installation files at this time
 */

/* These values identify type 1 lines */
#define RUNFILE		"E"
#define TEXTFILE	"T"
#define INSTFILE	"I"
#define ICONFILE	"B"

/* These values identify type 2 lines */
#define INSTB_PROD_NAME		"N"
#define INSTB_PROD_VERSION	"V"
#define INSTB_PROD_COMPANY	"C"
#define INSTB_PROD_ARCH		"A"
#define INSTB_APP_CATEGORY	"Y"
#define INSTB_OS_REQUIRED	"O"
#define INSTB_DIRECTORY		"DIRECTORY"
#define INSTB_ENDOFPRODUCT	"ENDOFPRODUCT"


/* these values identify modifiers for lines */
#define INSTB_ROLLINGDEMO	"R"
#define INSTB_APPDISABLED	"A"
#define INSTB_ASCIITEXT		"A"
#define INSTB_POSTSCRIPTTEXT	"P"
#define INSTB_ICON_X11		"X"
#define INSTB_ICON_PIXRECT	"P"

/* For installation - indicates whether or not shelltool is needed */
#define INSTB_USESHELLTOOL	"S"
#define INSTB_NOSHELLTOOL	"N"

#define INSTB_RD		1	/* Internal - rolling demo */
#define INSTB_AD		2	/* Internal - app disabled */
#define INSTB_AT		1	/* Internal ascii text */
#define INSTB_PT		2	/* Internal postscript text */
#define INSTB_X11		1	/* Internal - X11 icon */
#define INSTB_PIXRECT		2	/* Internal - Pixrect icon */

#define INSTB_US		1	/* Internal-use shelltool for install*/
#define INSTB_NS		2	/* Internal-no shelltool for install*/

#define INSTB_INFO_FILE		"_info"

#define LINE_IS_DIRECTORY(string)	(strcmp(string, INSTB_DIRECTORY) == 0)
#define LINE_IS_ENDOFPRODUCT(string)	(strcmp(string, INSTB_ENDOFPRODUCT) == 0)
#define LINE_IS_NAME(string)	(strcmp(string, INSTB_PROD_NAME) == 0)
#define LINE_IS_VERSION(string)	(strcmp(string, INSTB_PROD_VERSION) == 0)
#define LINE_IS_COMPANY(string)	(strcmp(string, INSTB_PROD_COMPANY) == 0)
#define LINE_IS_ARCH(string)	(strcmp(string, INSTB_PROD_ARCH) == 0)
#define LINE_IS_CATEGORY(string)	(strcmp(string, INSTB_APP_CATEGORY) \
					== 0)
#define LINE_IS_OS(string)		(strcmp(string, INSTB_OS_REQUIRED) == 0)
#define LINE_IS_ROLLINGDEMO(string)	(strcmp(string, INSTB_ROLLINGDEMO) == 0)
#define LINE_IS_APPDISABLED(string)	(strcmp(string, INSTB_APPDISABLED) == 0)
#define LINE_IS_ASCIITEXT(string)	(strcmp(string, INSTB_ASCIITEXT) == 0)
#define LINE_IS_POSTSCRIPT(string)	(strcmp(string, INSTB_POSTSCRIPT) == 0)
#define LINE_IS_RUNFILE(string)		(strcmp(string, RUNFILE) == 0)
#define LINE_IS_TEXTFILE(string)	(strcmp(string, TEXTFILE) == 0)
#define LINE_IS_INSTFILE(string)	(strcmp(string, INSTFILE) == 0)
#define LINE_IS_ICONFILE(string)	(strcmp(string, ICONFILE) == 0)

/* Architecture NAMES */
#define INSTB_SUN3_ARCH		"sun3"
#define INSTB_SUN3X_ARCH	"sun3x"
#define INSTB_SUN4_ARCH		"sun4"
#define INSTB_SUN4C_ARCH	"sun4c"
#define INSTB_SUN4M_ARCH	"sun4m"

#define INSTB_SUN3		1
#define INSTB_SUN3X		2
#define INSTB_SUN4		4
#define INSTB_SUN4C		8
#define INSTB_SUN4M		16

/* Macros from stat.h that are not in 4.0.3 */
#define	INSTB_S_ISDIR(m)	(((m)&S_IFMT) == S_IFDIR)
#define	INSTB_S_ISREG(m)	(((m)&S_IFMT) == S_IFREG)
