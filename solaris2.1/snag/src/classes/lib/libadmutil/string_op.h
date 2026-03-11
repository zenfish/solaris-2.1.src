/*  @(#)string_op.h 1.3 91/09/26 SMI  */

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _string_op_h
#define _string_op_h

/*
 * Miscellaneous string handling utility routines
 * that aren't available from the OS
 */
int modify_line_in_file(const char *filename, const char *lineidentifier,
    const int modtype);
/* modtypes for modify_line_in_file */
#define MLIF_COMMENT 1
#define MLIF_UNCOMMENT 2
char *strlwr(char *stringin);
char *strupr(char *stringin);
void itoa(const int inputnumber, char resultstringbuffer[]);
char *strcomment(const char *stringin);
char *struncomment(const char *stringin);
char *ip_addr_2_netnum(const char *ip_addr);
int parse_bootparams_entry(const char *bp_entry,
    char **bp_uniquehostname, char **bp_sharedhostname,
    char **bp_rootpath, char **bp_swappath, char **bp_dumppath,
    char **bp_execpath, char **bp_kvmpath);

#endif /* !_string_op_h */
