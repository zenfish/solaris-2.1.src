#ifndef lint
static char sccsid[]="@(#)fm.editops.c	4.5 24 Feb 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>

#include "fm.h"
#include "fm.extern.h"


int
fm_increment_copy_number(name, buf)
char *name, *buf ;
{
  Boolean hascopy = FALSE ;    /* Set if filename has "copy" number. */
  char *ptr, *sptr, tmp[MAXPATHLEN] ;
  int version = 0 ;

/* See if the filename already has a "copy" number. */

  if ((sptr = ptr = strrchr(name, '.')) != NULL)
    {
      hascopy = TRUE ;
      while (*++ptr)
        {
          if (*ptr < '0' || *ptr > '9')
            {
              hascopy = FALSE ;
              version = 0 ;
              break ;
            }
          else version = (version*10) + *ptr - '0' ;
        }
    }

/* Increment "copy" number (if any), and continue until a unique name. */

  do
    {
      version++ ;
      if (hascopy == TRUE)
        {
          STRCPY(tmp, name) ;
          tmp[sptr-name]= '\0' ;
          SPRINTF(buf, "%s.%d", tmp, version) ;
        }
      else SPRINTF(buf, "%s.%d", name, version) ;
    }
  while (access(buf, F_OK) == 0) ;
}


fm_select_new_files(old_time, wno)      /* Select all newly created files */
  time_t old_time;
  register int wno;
{
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  register int i;     /* Index */

  fm_treedeselect();
  for (f_p = Fm.file[wno]->object,
       l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects, i = 0;
    f_p < l_p; f_p++, i++)
    if ((*f_p)->mtime >= old_time)
    {
      (*f_p)->selected = TRUE;
      draw_ith(i, wno);
    }
}
