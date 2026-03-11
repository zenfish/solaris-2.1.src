#ifndef lint
static char sccsid[]="@(#)fm.edit.c	4.2 11/21/91 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/file.h>
#include <string.h>

#include "fm.h"
#include "fm.extern.h"


/*ARGSUSED*/
int
fm_edit(name, pattern, x, y)    /* Edit filename */
char *name ;                   /* Filename */
char *pattern ;                /* String pattern */
int x, y ;                      /* Screen coordinates */
{
  Boolean found ;
  char buf[MAXPATH+30] ;       /* Buffer */
  int argc ;
  char xpos[5], ypos[5] ;
  char *argv[50] ;
  char *r_p, *s_p ;
 
/*  It is now possible for the parameter name to consist of multiple
 *  filenames. If this is the case, then we don't want to do the access
 *  command. We assume there will be at least one space in the string
 *  if this is the case. This is not a perfect solution.
 */

  if (strchr(name, ' ') == NULL)
    if (access(name, R_OK) == -1)
      {
        fm_msg(TRUE, sys_errlist[errno]) ;
        return ;
      }
 
/* XXX: Now that the filemgr is exec'ing textedit, textedit cannot be
 *      told to do pattern matching.
 */

  if ((char *)Fm.editor == FM_TEXTEDIT) SPRINTF(buf, "textedit %s", name) ;
  else
    {

/*  If the user wishes to edit these file[s] using the other editor. First
 *  we check to see if the user has a $FILE defined as part of the "other
 *  editor" string. If this is the case, then this is replaced with the
 *  list of file[s]. Otherwise the filenames are appended to the end.
 */

      found = FALSE ;
      r_p = (char *)Fm.other_editor ;
      for (s_p = (char *)Fm.other_editor; *s_p; s_p++)
        if (*s_p == '$' && strncmp((char *)s_p+1, "FILE", 4) == 0)
          {
            found = TRUE ;
            STRNCPY((char *)buf, (char *)r_p, s_p - r_p) ;
            buf[s_p - r_p] = '\0' ;
            STRCAT((char *)buf, (char *)name) ;
            if (s_p + 1 && s_p + 5) STRCAT(buf, (char *)s_p + 5) ;
          }

      if (found == FALSE) SPRINTF((char *)buf, "%s %s", (char *)Fm.other_editor, name) ;
    }

  argc = fm_string_to_argv(buf, &argv[0]) ;

/* External editors don't need much care & attention... */
 
  if (x != FM_EMPTY)      /* Iconic window. */
    {
      SPRINTF((char *)xpos, "%d", x) ;
      SPRINTF((char *)ypos, "%d", y) ;
      argv[argc++] = (char *) "-Wi" ;
      argv[argc++] = (char *) "-WP" ;
      argv[argc++] = xpos ;
      argv[argc++] = ypos ;
    }
 
/* Terminate argv list and exec command. */

    argv[argc] = 0 ;
    fm_execit((char *) argv[0], (char **) argv) ;
    fm_free_argv(argv) ;
}
