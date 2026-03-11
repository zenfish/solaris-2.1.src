#ifndef lint
#ident   "@(#)dtest.c 1.5 92/07/09 SMI"
#endif    /* lint */
/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/param.h>
#include <string.h>
#include "disk_def.h"

extern struct disk    *disks;

extern char err_text[];

void print_disk();

static char *read_value();
static void err();
static void fail();

/* standalone for testing without screens.  */
main()
{
    struct disk *dp, *orig;
    int i, x, hog, size;

    /* printf("calling find_disks\n"); */
    /* for (orig=dp=find_disks(); dp; dp=dp->next) */
    for (orig=dp=_load_disks(); dp; dp=next_disk(dp))
        print_disk(dp);

/*
    set_type(D_SERVER);
    set_clients(6);
*/

    set_units(D_CYLS);
    for (dp=orig; dp; dp=next_disk(dp)) {
        init_disk(dp, D_DEFAULT);
        printf("\ncurrent disk\n");
        print_disk(dp);
    }

/*
    if ((x = set_size(orig, 2, 100)) < 0) 
        fprintf(stderr, "set size failed %d\n", x);
    printf("\n");
    print_disk(orig);
*/

    if ((x = set_free_hog(orig, -1)) < 0) 
        fprintf(stderr, "set hog failed %d\n", x);
    printf("\n");
    print_disk(orig);
    if ((x = set_size(orig, 2, 100)) < 0) 
        fprintf(stderr, "set size failed %d\n", x);
    printf("\n");
    print_disk(orig);
    if ((x = set_free_hog(orig, 7)) < 0) 
        fprintf(stderr, "set hog failed %d\n", x);
    printf("\n");
    print_disk(orig);
/*
    init_disk(orig, D_NONE);
    if ((x = set_mnt_pnt(orig, 6, "/usr")) < 0) 
        fprintf(stderr, "set mnt failed %d\n", x);
    if ((x = set_size(orig, 6, 50)) < 0) 
        fprintf(stderr, "set size failed %d\n", x);
    if ((x = set_start(orig, 7, 488)) < 0) 
        fprintf(stderr, "set start failed %d\n", x);
    if ((x = set_mnt_pnt(orig, 7, "/export")) < 0) 
        fprintf(stderr, "set mnt failed %d\n", x);
    if ((x = set_size(orig, 7, 49)) < 0) 
        fprintf(stderr, "set size failed %d\n", x);
    printf("\ncurrent disk\n");
    print_disk(orig);

    if ((x = set_mnt_pnt(orig, 5, "")) < 0) 
        fprintf(stderr, "set mnt failed %d\n", x);
    if ((x = set_size(orig, 5, 0)) < 0) 
        fprintf(stderr, "set mnt failed %d\n", x);
    if ((x = set_free_hog(orig, 6)) < 0) 
        fprintf(stderr, "set hog failed %d\n", x);
    if ((x = set_preserve(3, NO)) < 0) 
        fprintf(stderr, "set preserve failed %d\n", x);
    printf("\ncurrent disk\n");
    print_disk(orig);
*/

    x = chk_disks();
    if (x == D_OK)
        printf("DISKS OK\n");
    else if (x < 0)
        printf("ERROR: %s\n", err_text);
    else
        printf("WARNING: %s\n", err_text);

#ifndef DEBUG
    label_disks();
#endif
}

void print_disk(dp)
struct disk *dp;
{
    int i;

    printf(
       "%s %ldMB ncyl: %d  nhead: %d nsect: %d hog: %d state: 0x%x touch: %d\n",
             disk_name(dp), disk_size(dp), dp->ncyl, dp->nhead, dp->nsect,
             free_hog(dp), disk_state(dp), touch2(dp));
    for (i = 0; i < NUMPARTS; i++) {
        printf(
        "  %d strt: %4d blks: %7ld size: %7ld mnt: %-12s pres: %d\n",
           i, start(dp, i), size(dp, i), blocks2size(dp, size(dp, i)),
           mount(dp, i), preserve(dp, i));
    }
}

static char *read_value(char *prompt)
{
    static char     answer[100];

    printf("%s", prompt);
    gets(answer);

    return (answer);
}

static void err(err_string)
char *err_string;
{
    printf("Expected error: %s\n", err_string);
}

static void fail(err_string)
char *err_string;
{
    fprintf(stderr, "%s\n", err_string);
    exit(1);
    /* NOTREACHED */
}

daddr_t get_space_used(char *fs)
{
    /* 8000k = 10MB */
    if (strcmp(fs, "/usr") == 0) return(24000);
    if (strcmp(fs, "/usr/openwin") == 0) return(0);
    if (strcmp(fs, "/") == 0) return(16000);
    return(0);
}
