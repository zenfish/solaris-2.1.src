#ifndef lint
static	char sccsid[] = "@(#)dispatcher.c 2.9 91/11/12 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */
#include <stdio.h>
#include <sys/ioctl.h>
#ifdef	SVR4
#include <sys/uadmin.h>
#endif
#include "../../lib/include/libonline.h"

#define MAXARGS 30
#define MAXHOSTNAMELEN  64

/******************************************************************************
 * The purpose of this program is to lower the priority of the forked test    *
 * for better user interface response. Since we used vfork() in		      *
 * fork_test(), it is better not to lower the priority until now(this is also *
 * the reason for having this separate short progam).			      *
 ******************************************************************************/

extern	char	*getenv();

/*
 * arguments passed to dispatcher:
 *      priority pam testname s test_arguments
 * example:
 *      10 pam nettest s net_le0
 *
 * where argv[0] = 10, argv[1] = "up"/"3", etc.
 *
 * "pam" will be "up" for single processor machines.
 * note: pam = processor affinity mask.
 */

/*ARGSUSED*/
main(argc, argv)
	int	argc;
	char	*argv[];
{
  int	priority;
  int	memfd, pam, i;

  priority = atoi(argv[0]);
  if (priority != 0)
    (void)nice(priority);	/* lower the priority now, if requested */

  if (strcmp(argv[1], "up") != 0)	/* mp machines */
  {
    pam = atoi(argv[1]);
#ifdef	SVR4
    {
      if (pam == 0)
	uadmin(A_ASSIGN_CPU, 0, AC_CLR);
      else
	uadmin(A_ASSIGN_CPU, pam-1, AC_SET);	/* CPU number start from 0 */
    }
#else	SVR4
    {
      if (pam != 0)
      {
	pam = 1 << (pam-1);		/* CPU number start from 0 */
	memfd = open("/dev/null", 0);
	ioctl(memfd, MIOCSPAM, &pam);	/* set the processor affinity mask */
      }
    }
#endif	SVR4
  }

  execvp(argv[2], &argv[2]);  /* run the test, skip the priority and pam */
  perror("execvp(in dispatcher)");
  _exit(-1);
}
