/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident	"@(#)print_results.c 1.5 92/09/22"

#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/param.h>
#include <locale.h>
#include "software.h"

extern FILE		*status_file;

/*
 * Loops through package list for a product and prints out whichs ones
 * failed.
 */
void
print_pkg_info(Package_def *p, char *prod)
{
	Package_def *t;
	int i;
	short first_one;

	for (i=INSTALLED; i<=PARTIALLY; i++) {
		t = p;
		first_one = 1;
		while (t != (Package_def *)NULL) {
			if (t->status == i) {
				if (first_one) {
					switch (i) {
					case INSTALLED:
						fprintf(status_file,
		gettext("\t\tThe following %s packages were installed:\n"),
							prod);
						printf(
		gettext("\t\tThe following %s packages were installed:\n"),
							prod);
						break;
					case PARTIALLY:
						fprintf(status_file,
gettext("\t\tThere were problems installing the following %s packages:\n"),
							prod);
						printf(
gettext("\t\tThere were problems installing the following %s packages:\n"),
							prod);
						break;
					}
					first_one = 0;
				}
				fprintf(status_file,"\t\t\t%s\n",
							t->info->pkgid);
				printf("\t\t\t%s\n", t->info->pkgid);
			}
			t = t->next;
		}
	}
}

/*
 * Loops through products to see how many installed.  Reports cleanliness.
 *
 * If all products installed completly return ADM_SUCCESS
 * If some products failed, but none failed partially return ADM_FAILCLEAN
 * If some products failed partially return ADM_FAILDIRTY
 */
void
print_results(Product *pd, int exit_code)
{
Product	*t;
int		i;
short		have_one;

	fprintf(status_file,"\n");
	printf("\n");
	for (i=INSTALLED; i<=PARTIALLY; i++) {
		switch (i) {
			case INSTALLED:
				fprintf(status_file,
		gettext("The following products were installed:\n"));
				printf(
		gettext("The following products were installed:\n"));
				break;
			case PARTIALLY:
				fprintf(status_file,
	gettext("The following products were partially installed:\n"));
				printf(
	gettext("The following products were partially installed:\n"));
				break;
		}
		t = pd;
		have_one = 0;
		while (t != (Product *)NULL) {
			if (t->status == i) {
				if (strcmp(t->name,"") == 0) {
					if (t->pkgs != (Package_def *)NULL) {
						fprintf(status_file,
							"\t%s\n",
							t->pkgs->info->pkgid);
						printf("\t%s\n",
							t->pkgs->info->pkgid);
						have_one = 1;
					}
				} else {
					fprintf(status_file,"\t%s\n",
						t->name);
					printf("\t%s\n",t->name);
					have_one = 1;
				}
				print_pkg_info(t->pkgs,t->name);
			}
			t = t->next;
		}
		if (!have_one) {
			fprintf(status_file,gettext("\tnone\n"));
			printf(gettext("\tnone\n"));
		}
	}
	fprintf(status_file,"\n");

}
