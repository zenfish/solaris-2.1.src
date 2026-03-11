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
#ident "@(#)parse.c 1.11 92/09/01"
#endif

#include <stdio.h>
#include <sys/param.h>
#include <locale.h>
#include <fcntl.h>
#include "software.h"
#include "profile.h"
#include "disk.h"

extern Module	*mod;
extern struct fs	*module;

/*
 * parse out value from string passed in.
 */

void    parse_buffer(char *buf, char **s1, char **s2, char**s3, char**s4)
{
	char	*cp;

	*s1 = (char *)strdup(buf);
	*s2 = *s3 = *s4 = (char *) NULL;
	for(cp=*s1; *cp != '\0'; cp++) {
		if(*cp == ' ' || *cp == '\t') {
			*cp = '\0';
			for(cp++; *cp == ' ' || *cp == '\t'; cp++) ;
			if(!*s2)
				*s2 = cp;
			else if(!*s3)
				*s3 = cp;
			else if(!*s4)
				*s4 = cp;
		}
	}
}

int
match_module(Node *np)
{
	Module	* mp;

	mp = (Module *) np ->data;
	if (strcmp(mp->info->pkgid, module->name) == 0) {
		mod = mp;
		return(1);
	}
	return(0);
}


match_package(Node *np)
{
	Modinfo	* mp;

	mp = (Modinfo *) np ->data;
	if (strcmp(mp->pkgid, module->name) == 0) {
		mod = (Module *) mp;
		return(1);
	}
	return(0);
}


void
parse_profile( FILE *fp, struct profile_disk *pf_disk, 
		struct profile_sw *pf_sw, struct profile_gen *pf_gen)
{
	char           		buf[BUFSIZ + 1];
	char           		*cp, *s1, *s2, *s3, *s4;
	struct fs		** fsp;
	struct fs		** swap;
	struct pf_sw_def	** mp;
	struct pf_sw_def	** pkgp;
	int			meta;
	Module			*cmeta;

	fsp = &pf_disk->filesys;
	swap = &pf_disk->swapfile;
	mp = &pf_sw->cluster;
	pkgp = &pf_sw->pkg;

	/* initialize input arguments */
	pf_gen->inst_type = NULL;
	pf_gen->sys_type = NULL;
	pf_gen->prod = NULL;
	pf_sw->meta = NULL;
	pf_sw->cluster = NULL;
	pf_sw->pkg = NULL;
	pf_disk->partitioning = D_DEFAULT;
	pf_disk->filesys = NULL;
	pf_disk->swapfile = NULL;

	while (fgets(buf, BUFSIZ, fp))
	{
		/* ignore comments, newlines and empty lines */
		if (buf[0] == '#' || buf[0] == '\n' || buf[0] == '\0')
			continue;

		buf[strlen(buf) - 1] = '\0';
		parse_buffer(&buf[0], &s1, &s2, &s3, &s4);
		
		if (s1 == NULL) {
			printf(gettext("No Token/Keyword\n"));
			exit_to_sh();
		}
		if (s2 == NULL) {
			printf(gettext("Invalid specification %s\n"), buf);
			exit_to_sh();
		}

		if (strcasecmp(s1, "install_type") == 0) 
			if(pf_gen->inst_type)
				printf(gettext(
				   "Duplicate install type specification %s\n"),
				   buf);
			else
				pf_gen->inst_type = s2;

		else if (strcasecmp(s1, "system_type") == 0) 
			if(pf_gen->sys_type)
				printf(gettext(
				   "Duplicate system type specification %s\n"),
				   buf);
			else
				pf_gen->sys_type = s2;

		else if (strcasecmp(s1, "product") == 0) {
			if(!s3 || (pf_gen->prod=get_product(s2, s3)) == NULL) {
				printf(gettext(
				    "Invalid Product specification %s\n"), buf);
				exit_to_sh();
			}
			set_current_product(pf_gen->prod);
			load_modules();
		}

		else if (strcasecmp(s1, "partitioning") == 0) {
			if (strcasecmp(s2, "existing") == 0)
				pf_disk->partitioning = D_EXISTING;
			else
				pf_disk->partitioning = D_DEFAULT;
		}

		else if (strcasecmp(s1, "filesys") == 0) {
			if((*fsp = (struct fs*)xmalloc(sizeof(struct fs))) 
								== NULL) {
				printf(gettext("Malloc failed, exiting\n"));
				exit_to_sh();
			}
			if(strcasecmp(s2, "any") != 0) {
				printf(
		  gettext("Bad disk specified, 'any' is only allowed value\n"));
				exit_to_sh();
			}
		 	if(!s3) {
				printf(
				gettext("No size specified\n"));
				exit_to_sh();
			}
			/* valid mount points must start with '/' */
		 	if(!s4 || strncmp(s4,"/",1) != 0 && 
					strcmp(s4,"swap")){
				printf(
		                       gettext("Bad mount point %s specified\n"),
						s4);
				exit_to_sh();
			}
			(*fsp)->name = s4;
			(*fsp)->size = s3;
			(*fsp)->next = NULL;
			fsp = &((*fsp)->next);
		}

		else if (strcasecmp(s1, "swapfile") == 0) {
			if((*swap = (struct fs*)xmalloc(sizeof(struct fs))) 
								== NULL) {
				printf(gettext("Malloc failed, exiting\n"));
				exit_to_sh();
			}
			if(!s3) {
				printf(gettext("No swapfile size specified\n"));
				exit_to_sh();
			} 
			(*swap)->name = s2;
			(*swap)->size = s3;
			(*swap)->next = NULL;
			swap = &((*swap)->next);
		}

		else if (strcasecmp(s1, "cluster") == 0) {
			meta = 0;
			for(cmeta = get_mod_hier(); cmeta != NULL; 
							cmeta = cmeta->next){
				if(strcmp(s2,cmeta->info->pkgid) == 0) {
					if(pf_sw->meta)
						printf(gettext("Duplicate configuration cluster specification, ignoring %s\n"),buf);
					else
						pf_sw->meta = s2;
					meta = 1;
					break;
				}
			}
			/* if it was a meta cluster, stop here */
			if (meta == 0) {
				if((*mp = (struct pf_sw_def*) xmalloc(
						sizeof(struct fs))) == NULL) {
					printf(
					gettext("Malloc failed, exiting\n"));
					exit_to_sh();
				}
				(*mp)->name = s2;
				if(!s3 || (strcasecmp(s3, "delete") != 0))
					(*mp)->delta = SELECTED;
				else
					(*mp)->delta = UNSELECTED;
				(*mp)->next = NULL;
				mp = &((*mp)->next);
			}
		}

		else if (strcasecmp(s1, "package") == 0) {
			if((*pkgp=(struct pf_sw_def*)xmalloc(
						sizeof(struct fs))) == NULL) {
				printf(gettext("Malloc failed, exiting\n"));
				exit_to_sh();
			}
			(*pkgp)->name = s2;
			if(!s3 || (strcasecmp(s3, "delete") != 0))
				(*pkgp)->delta = SELECTED;
			else
				(*pkgp)->delta = UNSELECTED;
			(*pkgp)->next = NULL;
			pkgp = &((*pkgp)->next);
		}
	} 
} 


	
