/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)group_test.c	1.2	92/08/05 SMI"

/*
 * Test driver program for the user group management routines in libadmdb.
 */

#include <stdio.h>
#include <admdb.h>
#include <cl_database_parms.h>

#define USAGE "Usage: %s set|remove|list nameservice username [ group_list ]\n"

int
main(
	int argc, 
	char **argv)
{
	char buf1[2048], buf2[2048];
	Db_error *db_err;
	int i;
	ulong_t ns;
	int status;

	if (argc < 3) {
		fprintf(stderr, USAGE, argv[0]);
		exit(1);
	}
	buf1[0] = buf2[0] = '\0';
	if (!strcmp(argv[2], DB_VAL_NS_UFS))
		ns = DB_NS_UFS;
	else if (!strcmp(argv[2], DB_VAL_NS_NIS))
		ns = DB_NS_NIS;
	else if (!strcmp(argv[2], DB_VAL_NS_NIS_PLUS))
		ns = DB_NS_NISPLUS;
	else {
		fprintf(stderr, "Bad nameservice: %s\n", argv[2]);
		exit(1);
	}

	if (!strcmp(argv[1], "set")) {
		for (i = 4; argv[i] != NULL; ++i) {
			if (i != 4)
				strcat(buf1, " ");
			strcat(buf1, argv[i]);
		}
		status = set_user_groups(ns, "", &db_err, argv[3], buf1, buf2);
		if (status != 0) {
			fprintf(stderr, "set: %s\n", db_err->msg);
			exit(1);
		} else {
			printf("GID list is %s\n", buf2);
		}
	} else if (!strcmp(argv[1], "remove")) {
		status = remove_user_groups(ns, "", &db_err, argv[3]);
		if (status != 0) {
			fprintf(stderr, "remove: %s\n", db_err->msg);
			exit(1);
		}
	} else if (!strcmp(argv[1], "list")) {
		status = list_user_groups(ns, "", &db_err, argv[3], buf1, buf2);
		if (status != 0) {
			fprintf(stderr, "list: %s\n", db_err->msg);
			exit(1);
		} else {
			printf("Group list is %s\n", buf1);
			printf("GID list is %s\n", buf2);
		}
	} else {
		fprintf(stderr, "Bad action: %s\n", argv[1]);
		exit(1);
	}
	
	exit(0);
}
