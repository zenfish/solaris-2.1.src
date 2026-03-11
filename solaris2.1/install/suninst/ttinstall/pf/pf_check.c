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

#ifndef lint
#ident "$SunId:$"
#endif

#include <stdio.h>
#include <signal.h>
#include <sys/param.h>
#include <fcntl.h>
#include <locale.h>
#include <libintl.h>
#include <sys/mntent.h>
#include "functions.h"
#include "environ.h"
#include "profile.h"
#include "install.h"
#include "disk.h"

int match_module(Node * np);
int match_package(Node * np);

extern FILE *status_file;
Module	*mod;
char	*module;
/*extern Package_def	*pkg; */

main(argc, argv, environ)
	int             argc;
	char          **argv;
	char          **environ;
{
	struct profile_sw	pf_sw;
	Product			*product;
	FILE			*fp;
	char           		buf[BUFSIZ + 1];
	char           		*cp, *s1, *s2, *s3;
	struct pf_sw_def	**mp;
	struct pf_sw_def	**pkgp;
	Module			*cmeta;
	char			*cdptr = NULL;
	char			*profile;

	/* set status file to stderr */
	status_file = stderr;
	
	if(argc == 3) {
		profile = argv[1];
		cdptr = argv[2];
	} else {
		printf(gettext("Usage: pfcheck profile [cdrom location]\n")); 
		exit(-1);
	}

	/* check for valid profile name */
	if(((fp = fopen(profile,"r")) == (FILE*)NULL)) {
		printf(gettext("Unable to open profile %s\n"), profile);
		exit(-1);
	}

	/* set up for software error messages */
	set_progname(argv[0]);
	load_products(cdptr);
	product = get_current_product();
	load_modules();

	mp = &pf_sw.cluster;
	pkgp = &pf_sw.pkg;
	pf_sw.meta = NULL;
	*mp = *pkgp = NULL;

	while (fgets(buf, BUFSIZ, fp))
	{
		if (buf[0] == '#' || buf[0] == '\n')
			continue;
		buf[strlen(buf) - 1] = '\0';

		s1 = s2 = s3 = (char *) NULL;
		if((cp = (char*)strtok(buf," ")) != NULL)
			s1 = (char*)strdup(cp);
		if((cp = (char*)strtok(NULL," ")) != NULL)
			s2 = (char*)strdup(cp);
		if((cp = (char*)strtok(NULL," ")) != NULL)
			s3 = (char*)strdup(cp);
		
		if (s1 == NULL || s2 == NULL) {
			continue;
		}

		if (strcasecmp(s1, "product") == 0) {
			if(!s3)
				printf(gettext("Product not fully specified: %s\n"), buf);
			if((product=get_product(s2,s3)) == NULL){
				printf(gettext("Invalid product specified %s %s\n"), s2, s3);
			} else {
				set_current_product(product);
				load_modules();
			}
		}

		else if (strcasecmp(s1, "cluster") == 0) {
			for(cmeta = get_mod_hier(); cmeta != NULL; 								cmeta = cmeta->next){
				if(strcmp(s2,cmeta->info->pkgid) == 0){
					pf_sw.meta = s2;
					break;
				}
			}
			if(cmeta == NULL || strcmp(s2,cmeta->info->pkgid) != 0){
				module = s2;
				if(walklist(product->clusters, match_module) 
									== 0) {
					printf(gettext(
						"Invalid cluster name %s\n"), 
									module);
				}		
			}
		}
		else if (strcasecmp(s1, "package") == 0) {
			if(!s3) {
				printf(gettext("Invalid package definition: package %s\n"), s2);
				continue;
			}
			module = s2;
			if(walklist(product->packages, match_package) == 0) {
				printf(gettext("Invalid package name %s\n"), 
								module);
				continue;
			}		
		}
	} 

	exit(0);
}



int match_module(Node *np)
{
	Module	* mp;
	
	mp = (Module *) np ->data;
	if (strcmp(mp->info->pkgid, module) == 0) {
		mod = mp;
		return(1);
	}
	return(0);
}


int match_package(Node *np)
{
	Modinfo	* mp;

	mp = (Modinfo *) np ->data;
	if (strcmp(mp->pkgid, module) == 0) {
		mod = (Module *) mp;
		return(1);
	}
	return(0);
}



	
