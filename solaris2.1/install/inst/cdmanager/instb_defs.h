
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

/*
 * instb_defs.h
 *
 * Definitions needed all over the place
 */

#define INSTB_VERSION		"2.2"
#define INSTB_INFO_LINELENGTH	1050
#define MAX_CATEGORY_CHAR	30
#define MAXCHAR			255
#define MAXPATHLEN		1024
#define MENUNAMELENGTH          50      /* Length of name of menu entry */
#define COMMANDARGLEN		255
#define MAX_VS_CHAR		255
#define MAX_CO_CHAR		255
#define MAX_OS_CHAR		255
/* Information about command line arguments */
#define INSTB_MAXARGS		12
#define CHARS_PER_ARG		255


/* List index used for end of list */
#define INSTB_NOTINUSE	-1
#define INSTB_INUSE	0
#define INSTB_OK	0
#define INSTB_REPAINT	1

/* Name of the environment variable for default Cad */
#define INSTALLAPPDIR		"INSTALLAPPDIR"
#define INSTALLDIR		"INSTALLDIR"
#define OPENWINHOME		"OPENWINHOME"
/*
 * For version 2 - check strings for determining of OW is running
 */
#define INSTB_OPENWINCHECK	"DISPLAY"
#define INSTB_OPENWINFLAG	"-Wr"
#define INSTB_LONG_OPENWINFLAG	"-display"

#define DIRECTORYARG		"-d"
#define FORCENOTOC		"-P"
#define DEBUGFILE		"/tmp/instb_debug"
#define POSTVIEW		"pageview"
#define BIN			"bin"
#define SUN_ROLLINGDEMO_TOOL	"screendemo"
#define INSTB_SHELLTOOL		"cmdtool"
#define INSTB_MP		" -m"
#define INSTB_PROD		" -p"
#define INSTB_SHELL		"/bin/csh"
#define INSTB_CMD		"-c"
#define SHELLTOOL_BIN		"bin/xview"
#define ADD_ICON		"-WI"
#define ADD_FRAME_LABEL		"-Wl"
#define ADD_ICON_LABEL		"-WL"
#define INSTB_SESSION_ICON_PATH	"bin/Session.icon"
#define SESSION_ICON		"Session.icon"
#define CSHELL			"csh"
#define INSTB_PRINT_COMMAND	"pr "
#define INSTB_TO_LPR		"  | lpr"
#define CDRUNINSTALLPATH	"bin/cdruninstall"

/* Name of directory "all" */
#define INSTB_ALL		"all"
/* The directories DOT and DOTDOT */
#define DOT			"."
#define DOTDOT			".."

/* Char values */
#define INSTB_FIELDSEPARATOR	':'
#define INSTB_ESCAPE_CHAR	'\\'
#define INSTB_COMMA		','
#define INSTB_BLANK		' '
#define INSTB_GT		'>'
#define INSTB_TAB		'\t'
#define INSTB_NEWLINE		'\n'
#define INSTB_SLASH_CHAR	'/'

#define INSTB_SLASH_STRING	"/"
#define INSTB_BLANK_STRING	" "
#define INSTB_COMMA_STRING	", "
#define INSTB_NEWLINE_STRING	"\n"
#define INSTB_INIT_STRING	"."

/* Used for saving old cads */
#define NUMDIR		3
#define OLDCAD		0
#define REALOLDCAD	1
#define REALREALOLDCAD	2

/* Rows and columns in display array */
#define MAXNUMROW		10
#define MAXNUMCOLUMN		5

#define INSTB_YES		"YES"
#define INSTB_NO		"NO"

#define INSTB_INFO_TOC		"_infotoc"
