#ifndef lint
#ifndef sccs
static char sccsid[] = "@(#)fm.mount.c	4.1 8/13/91 Copyright 1987-1990 Sun Microsystem, Inc." ;
#endif /*sccs*/
#endif /*lint*/

/*  Copyright (c) 1987, 1988, 1989 Sun Microsystems, Inc.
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

/*  This file contains functions which require root permission to pull
 *  off.  This minimizes the possible damage that can happen while
 *  having root privileges.
 *
 *  Available Parameters with Functions:             (argv[1] = function)
 *
 *  directory  /bin/mkdir argv[2]
 *             make a directory (755 permissions).
 *             default directory is /diskette.
 *
 *  eject      /bin/eject /dev/r(argv[2])
 *             eject a diskette or cd.
 *             default file is /dev/rfd0c.
 *
 *  mount      /etc/mount -o rw /dev/argv[2] argv[3]
 *             mount a diskette at the given directory.
 *             defaults are /dev/fd0c and /diskette respectively.
 *
 *  mountr     /etc/mount -o ro /dev/argv[2] argv[3]
 *             mount a diskette or cd (read-only) at the given directory.
 *             defaults are /dev/fd0c and /diskette respectively.
 *
 *  umount     /etc/umount argv[2]
 *             unmount a diskette or cd from the given directory.
 *             default directory is /diskette
 */

#include <stdio.h>
#include <errno.h>
#include <sys/file.h>

#define  FPRINTF  (void) fprintf
#define  SPRINTF  (void) sprintf
#define  STRCPY   (void) strcpy
#define  UMASK    (void) umask

extern int errno ;
extern void exit() ;

int debug = 0 ;


/*ARGSUSED*/
main(argc, argv)
int argc ;
char *argv[] ;
{
  char cmd[512], errmes[120], dname[20] ;
  int status ;
  extern int errno ;

  status = 0 ;

  if ((argv[1] != NULL && (strcmp(argv[1], "debug") == NULL)) ||
      (argv[2] != NULL && (strcmp(argv[2], "debug") == NULL)))
    debug = 1 ;

/* Directory. */

  if (argv[1] != NULL && strcmp(argv[1], "directory") == 0)
    {
      if (argv[2] == NULL) STRCPY(dname, "/diskette") ;
      else                 STRCPY(dname, argv[2]) ;
      if (access(dname, F_OK) == -1)
        {
          status = mkdir(dname, 0755) ;
          if (status == -1)
            {
              status = errno ;
              if (debug)
                {
                  SPRINTF(errmes, "%s: unable to make directory %s",
                                  argv[0], dname) ;
                  perror(errmes) ;
                }
            }
        }
    }

/* Eject. */

  else if (argv[1] != NULL && strcmp(argv[1], "eject") == 0)
    {
      SPRINTF(cmd, "/bin/eject %s",
                   (argv[2] != NULL) ? argv[2] : "/dev/rfd0c") ;
      status = run(argv[0], cmd, "eject") ;
    }

/* Mount. */

  else if (argv[1] != NULL && strcmp(argv[1], "mount") == 0)
    {
      SPRINTF(cmd, "/etc/mount -o rw /dev/%s %s",
                   (argv[2] != NULL) ? argv[2] : "fd0c",
                   (argv[3] != NULL) ? argv[3] : "/diskette") ;
      status = run(argv[0], cmd, "mount") ;
    }

/* Mountr. */

  else if (argv[1] != NULL && strcmp(argv[1], "mountr") == 0)
    {
      SPRINTF(cmd, "/etc/mount -o ro /dev/%s %s",
                   (argv[2] != NULL) ? argv[2] : "fd0c",
                   (argv[3] != NULL) ? argv[3] : "/diskette") ;
      status = run(argv[0], cmd, "mount (read-only)") ;
    }

/* Umount. */

  else if (argv[1] != NULL && strcmp(argv[1], "umount") == 0)
    {
      SPRINTF(cmd, "/etc/umount %s",
                   (argv[2] != NULL) ? argv[2] : "/diskette") ;
      status = run(argv[0], cmd, "unmount") ;
    }
  else if (debug) FPRINTF(stderr, "%s: improper usage\n", argv[0]) ;

  exit(status) ;
/*NOTREACHED*/
}


run(progname, cmd, mstr)
char *progname, *cmd, *mstr ;
{
  char err[80] ;
  int status ;

  status = 0 ;
  if (system(cmd))
    {
      if (errno != 127) errno >>= 8 ;
      status = errno ;
      if (debug)
        {
          SPRINTF(err, "%s: unable to %s diskette", progname, mstr) ;
          perror(err) ;
        }
    }
  return(status) ;
}
