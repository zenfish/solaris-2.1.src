/*      @(#)psm.h	1.2 19 Dec 1990 SMI      */

/*
 *	(c) Copyright 1990 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */


#define NEW(t)   ((t *) calloc(sizeof(t), 1))
#define NEWSTR(s) (strdup(s))

typedef struct process {
    int pid;
    char *name;
    Pm_task *task;
    int state;
    int new:1;
    int dead:1;
    int changed:1;
} Process_t;

