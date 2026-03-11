#ifndef lint
static char sccsid[]="@(#)fm.glob.c	4.5 13 Jan 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include "fm.h"

Fm_Object Fm ;

/*  setup_messages() initializes all filemgr messages in an array */
void
setup_messages(msg)
WCHAR *msg[] ;
{

/* Initialize message array */

  msg[MEWIN]            = (WCHAR *) MGET(
               "Sorry, can't create new window; try deleting some windows") ;

  msg[MENOMEMORY]       = (WCHAR *) MGET("Out of memory") ;
  msg[MECHDIR]          = (WCHAR *) MGET("Can't read directory for folder '%s': %s") ;
  msg[MPRINT]           = (WCHAR *) MGET("Sent files to printer") ;
  msg[MECREAT]          = (WCHAR *) MGET("Can't create '%s': %s") ;
  msg[MEDELETE]         = (WCHAR *) MGET("Can't remove '%s': %s") ;
  msg[MESELFIRST]       = (WCHAR *) MGET("You must select something first") ;
  msg[MLINK]            = (WCHAR *) MGET("Link") ;
  msg[MPASTECLIPBOARD] 	= (WCHAR *) MGET("%sing '%s' from clipboard...") ;
/* STRING_EXTRACTION fm.message :
 * Abbreviation of "Move"
 */
  msg[MMOV]             = (WCHAR *) MGET("Mov") ;
  msg[MSUCCEED]         = (WCHAR *) MGET("%s to '%s' succeeded") ;
  msg[MCOPY]            = (WCHAR *) MGET("Copy") ;
  msg[MMOVE]            = (WCHAR *) MGET("Move") ;
  msg[MEREAD]           = (WCHAR *) MGET("Can't read '%s': %s") ;

  msg[MCONFIRMDEL]      = (WCHAR *) MGET(
                          "Are you sure you want to remove these file(s)?") ;

  msg[MEDELFAILED]      = (WCHAR *) MGET("Removing '%s' failed: %s") ;
  msg[MEEXIST]          = (WCHAR *) MGET("Sorry, '%s' already exists") ;
  msg[MRENAME]          = (WCHAR *) MGET("Renaming '%s'...") ;

  msg[MERENAMEPERM]     = (WCHAR *) MGET(
                "You don't have permission to rename '%s' in this folder") ;

  msg[ME2MANYFILES]     = (WCHAR *) MGET("Can't display more than %d files") ;
  msg[MEFIND]           = (WCHAR *) MGET("Can't find '%s'") ;
  msg[MERENAME]         = (WCHAR *) MGET("Can't rename '%s': %s") ;

  msg[MEDATE]           = (WCHAR *) MGET(
                       "Invalid '%s' date; try month/day/year, eg 12/25/88") ;

  msg[MEOWNER]          = (WCHAR *) MGET("%s is not a valid owner name") ;

  msg[MSEARCH]          = (WCHAR *) MGET(
                          "Will search from current folder: '%s'") ;

  msg[MEPTY]            = (WCHAR *) MGET("Ran out of pty's:  Find aborted") ;

  msg[MESELN]           = (WCHAR *) MGET(
                "filemgr: seln_create() failed; Restart selection service\n") ;

  msg[MHOWTOPASTE]      = (WCHAR *) MGET(
       "%s these file(s) by opening the target folder and selecting 'Paste'") ;

  msg[MENOSELN]         = (WCHAR *) MGET("No selection on clipboard") ;
  msg[MEHIDDEN]         = (WCHAR *) MGET("Please set Show Hidden Files") ;

  msg[MECMD]            = (WCHAR *) MGET(
                       "Command failed; check console or cmdtool for errors") ;

  msg[MEXEC]            = (WCHAR *) MGET(
                   "Starting '%s'; errors may display on console or cmdtool") ;

  msg[MEXPANDALL_1]     = (WCHAR *) MGET(
                          "This operation may take some time...") ;

  msg[MEXPANDALL_2]     = (WCHAR *) MGET("Operation Stopped") ;
  msg[MYES]             = (WCHAR *) MGET("Yes") ;
  msg[MNO]              = (WCHAR *) MGET("No") ;
  msg[MLINKEDTO]        = (WCHAR *) MGET("%s linked to %s") ;
  msg[MSEARCHING]       = (WCHAR *) MGET("Searching...") ;
  msg[MNFILESFOUND]     = (WCHAR *) MGET("%d file(s) found") ;
  msg[MNOTHINGFOUND]    = (WCHAR *) MGET("Nothing found") ;
  msg[MEPROPSSYNTAX]    = (WCHAR *) MGET("Illegal/obsolete syntax in '%s'") ;
  msg[MMAILAPPEND]      = (WCHAR *) MGET("Appended to folder %s") ;

  msg[MAPPINSHELLTOOL]  = (WCHAR *) MGET(
                    "Do you want to start this application in a shelltool?") ;

  msg[MUNSAVEDEDITS]    = (WCHAR *) MGET(
                          "You have unsaved edits, what do you want to do?") ;

  msg[MSAVEEDITS]       = (WCHAR *) MGET("Save edits") ;
  msg[MDISCARDEDITS]    = (WCHAR *) MGET("Discard edits") ;
  msg[MCANCEL]          = (WCHAR *) MGET("Cancel") ;

  msg[MMULTSELNS]       = (WCHAR *) MGET(
                          "Multiple selections: click property to activate") ;

  msg[MUNKNOWNOWNER]      = (WCHAR *) MGET("Unknown owner") ;
  msg[MUNKNOWNGROUP]      = (WCHAR *) MGET("Unknown group") ;
  msg[MENTRY]             = (WCHAR *) MGET("Entry") ;
  msg[DELETE_WASTEBASKET] = (WCHAR *) MGET("Delete all files in wastebasket?") ;

  msg[NEED_HOME_VAR]      = (WCHAR *) EGET(
                            "Need to set $HOME environment variable") ;

  msg[BAD_START_DIR]      = (WCHAR *) EGET("Warning: Invalid start directory") ;

  msg[DEBUGGING_ON]       = (WCHAR *) EGET(
                          "Debugging turned ON") ;

  msg[BAD_INTERVAL]       = (WCHAR *) EGET(
                         "Warning: Invalid interval %d. Using default of %d") ;

  msg[NO_INTERVAL]        = (WCHAR *) EGET(
                     "Warning: No interval value given. Using default of %d") ;

  msg[USAGE]              = (WCHAR *) MGET(
        "Usage %s: [-a] [-c] [-r] [-ver] [-d directory ] [-i interval]") ;

  msg[XV_CREATE_ERROR]    = (WCHAR *) EGET( "xv_create() error\n") ;

/* STRING_EXTRACTION fm.error :
 * To display X error codes
 */
  msg[X_ERROR]            = (WCHAR *) EGET(
     "\nX Error (intercepted): %s\nMajor Request Code   : %d\nMinor Request Code   : %d\nResource ID (XID)    : %u\nError Serial Number  : %u\n") ;

  msg[BAD_TERMINATE]      = (WCHAR *) EGET(
                            "Invalid termination request received: %d") ;
}
