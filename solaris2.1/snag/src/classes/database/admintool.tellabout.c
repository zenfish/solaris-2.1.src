ERROR
This module is obsolete
The real code is in .../src/classes/object/admintool.tellabout.c
At runtime other classes refer to a common copy through a symlink
 admintool.tellabout -> ../object/admintool.tellabout
This source should be deleted as soon as it's clear the
sharing builds and works okay. 

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)admintool.tellabout.c	1.2	92/06/03 SMI"

/*
 * admintool.tellabout.c
 * This module implements the method for returning information about
 * the display method that resides in the same class. It reads a file
 * named "admintool.info_text" and returns the text lines to the caller
 * as formatted method results.
 */

/*
 * Created 18 Oct 91 by Paul Sawyer
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <admin/adm_fw.h>

#define INFO_FILE_NAME	".info.text"
#define CANT_OPEN	"Cannot find information file."
#define EMPTY_FILE	"Information file is empty."
#define ARG_NAME	"info_string"
#define MAX_LINES	10

void
main (argc, argv)
	int		argc;
	char		**argv;
{
int		n;
char		*status;
Adm_arg		*admarg;
FILE		*infile;
char		line_in[100];
int		line_count;

adm_init ();

infile = fopen (INFO_FILE_NAME, "r");
if (infile == NULL)
	{
	adm_args_set (ARG_NAME, ADM_STRING, strlen(CANT_OPEN), CANT_OPEN);
	adm_args_markr();
	exit (ADM_SUCCESS);
	}
status = fgets (line_in, sizeof(line_in), infile);
if (feof(stdin)) 
	{
	adm_args_set (ARG_NAME, ADM_STRING, strlen(EMPTY_FILE), EMPTY_FILE);
	adm_args_markr();
	exit (ADM_SUCCESS);
	}
line_count = 1;
while (!feof(infile) /* && line_count < MAX_LINES */ )
	{
	/* Discard the newline character at the end of the string. */
	line_in[strlen(line_in)-1] = NULL;
	adm_args_set (ARG_NAME, ADM_STRING, strlen(line_in), line_in);
	adm_args_markr();
	line_count++;
	status = fgets (line_in, sizeof(line_in), infile);
	}
fclose (infile);
exit (ADM_SUCCESS);
}
