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
#ident "@(#)main.c 1.17 92/08/25"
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

extern void match_module(Node * np);
extern void match_package(Node * np);

void config_other_fs(struct disk *disk);
void config_size(struct profile_disk pf_disk, struct disk **disk, 
		struct swapvfy *verify, int *swap);
void set_swapfile_space(struct profile_disk pf_disk, struct swapvfy **vfy);

extern FILE *status_file;
Module	*mod;
struct pf_sw_def	*module;
extern Package_def	*pkg;
extern struct fs	*swapfile;
extern LocalFS		lfs[];
struct	fs		*afs[NMOUNTS];
struct	fs		*nofs[NMOUNTS];
int			num_fs = 0;
int			num_nouse = 0;
char 			*r_disk = NULL;
struct disk		*root_disk = NULL;
int			orig[N_LOCAL_FS];

main(argc, argv, environ)
	int             argc;
	char          **argv;
	char          **environ;
{
	struct profile_disk	pf_disk;
	struct profile_sw	pf_sw;
	struct profile_gen	pf_gen;
	FILE			*fp;
	struct disk		*disk;
	struct disk		*disk_head;
	struct mnt_pnt		mp_info;
	struct fs		*fs;
	struct swapvfy		*verify;
	int			i;
	int			swap = 0;

	sigignore(SIGHUP);
	sigignore(SIGPIPE);
	sigignore(SIGALRM);
	sigignore(SIGTERM);
	sigignore(SIGURG);
	sigignore(SIGCONT);
	sigignore(SIGTTIN);
	sigignore(SIGTTOU);
	sigignore(SIGIO);
	sigignore(SIGXCPU);
	sigignore(SIGXFSZ);
	sigignore(SIGVTALRM);
	sigignore(SIGPROF);
	sigignore(SIGWINCH);
	sigignore(SIGUSR1);
	sigignore(SIGUSR2);
	signal(SIGTSTP, exec_sh);
	signal(SIGINT, exec_sh);
	signal(SIGQUIT, exec_sh);
	signal(SIGILL, exec_sh);
	signal(SIGTRAP, exec_sh);
	signal(SIGEMT, exec_sh);
	signal(SIGFPE, exec_sh);
	signal(SIGBUS, exec_sh);
	signal(SIGSEGV, exec_sh);
	signal(SIGSYS, exec_sh);
	signal(SIGQUIT, exec_sh);

	/*
	 * Set all of the program's locale categories from the environment,
	 * and set the domain for gettext() calls.  
	 */   

	set_current_locale(setlocale(LC_ALL, ""));
	textdomain("install");

	/* check for argument and profile validity */
	if((argc < 2) || (argc > 3)) {
		printf(gettext("Usage: pfinstall <profile> <root disk>\n"));
		exit_to_sh();
	}
	if((fp = fopen(argv[1],"r")) == (FILE*)NULL) {
		printf(gettext("Unable to open profile name %s\n"), argv[1]);
		exit_to_sh();
	}

	/* set up to use correct root disk */
	if(argc == 3) {
		/* is it in cxtxdx or /dev/dsk/cxtxdxsx form? */
		if((r_disk = (char*)strrchr(argv[2], '/')) == NULL)
			r_disk = argv[2];
		else {
			r_disk++;
			strtok(r_disk, "s");
		}
	}

	/* set up for software error messages */
	set_progname(argv[0]);

	/* load software modules */
	load_products(NULL);
	load_modules();

	/* parse profile, pf_disk, pf_sw and pf_gen are initialized on return */
	parse_profile(fp, &pf_disk, &pf_sw, &pf_gen);

	/* verify a valid install type was specified */
	if(pf_gen.inst_type && 
			strcasecmp(pf_gen.inst_type,"Initial_install")!= 0) {
		printf(gettext("Invalid install type specified, defaulting to Initial_install\n"));
	}	
		
	/* set machine type for disk and software libraries */
	if(pf_gen.sys_type && strcasecmp(pf_gen.sys_type, "Standalone") == 0) {
		set_machinetype(D_STANDALONE);
		set_type(D_STANDALONE);
	} else {
		printf(gettext("Invalid system type specified, defaulting to Standalone\n"));
		set_machinetype(D_STANDALONE);
		set_type(D_STANDALONE);
	}	

	/* if no product is selected, get the default one */
	if(pf_gen.prod == NULL) {
		pf_gen.prod = get_current_product();
	}

	/* Mark the chosen meta cluster, default of end user if none selected */
	if(pf_sw.meta == NULL) {
		pf_sw.meta = ENDUSER_METACLUSTER;
	} else if(strcmp(pf_sw.meta, ENDUSER_METACLUSTER) != 0) {
		mark_metacluster(ENDUSER_METACLUSTER,UNSELECTED);
		mark_metacluster(pf_sw.meta,SELECTED);
	}
	printf(gettext("Selecting %s cluster\n"), pf_sw.meta);

	/* walk thru the list of modules setting clusters as requested */
	for(module = pf_sw.cluster; module != NULL; module = module->next) {
		if(walklist(pf_gen.prod->clusters, match_module) == 0) {
			printf(gettext("Unknown cluster: %s, ignored\n"),
				module->name);
			continue;
		}
		if(module->delta == SELECTED) {
			if(cluster_status(mod) != SELECTED)
				toggle_module(mod);
			printf(gettext("Selecting %s\n"),mod->info->pkgid);
		} else {	
			if(cluster_status(mod) != UNSELECTED)
				toggle_module(mod);
			printf(gettext("Deselecting %s\n"), mod->info->pkgid);
		}	
	}	

	/* walk thru the list of modules setting packages as requested */
	for(module = pf_sw.pkg; module != NULL; module = module->next) {
		if(walklist(pf_gen.prod->packages, match_package) == 0) {
			printf(gettext("Unknown package: %s, ignored\n"),
				module->name);
			continue;
		}
		if(module->delta == SELECTED) {
			((Modinfo*)mod)->status = SELECTED;
			((Modinfo*)mod)->refcnt += 1;
			printf(gettext("Selecting %s\n"),((Modinfo*)mod)->pkgid);
		} else {	
			((Modinfo*)mod)->refcnt = 0;
			((Modinfo*)mod)->status = UNSELECTED;
			printf(gettext("Deselecting %s\n"),((Modinfo*)mod)->pkgid);
		}	
	}	

	/* set space calculations based on the software chosen */
	update_space();

	/* Do the disk setup */
	if((disk_head = find_disks()) == (struct disk *)NULL ) {
		printf(gettext("No disks on system\n"));
		exit_to_sh();
	}

	/* if the root disk is specified, locate it in the disk chain */
	if(r_disk) {
		for(disk = disk_head; disk && strcmp(disk_name(disk), r_disk); 
							disk = next_disk(disk)) 
			;

		if(disk) 
			root_disk = disk;
		else {
			printf(gettext(
				"Root disk specified %s is not on system\n"),
				r_disk);
			exit_to_sh();
		}
	}

	if(pf_disk.partitioning == D_EXISTING) {
		/* use existing partitioning */
		for(disk = disk_head; disk && disk_name(disk) != (char *) NULL;
						disk = next_disk(disk)) {

			printf(gettext("Configuring disk %s\n"),
							disk_name(disk));
			init_disk(disk, D_EXISTING);
			/* only configure the disks needed */
			if(filesys_ok() == 0)
				break;
		}

		/* verify that the file systems configured look ok */
		if(find_mnt_pnt("/", &mp_info) == 0) {
			printf(gettext("No root mount point found\n"));
			exit_to_sh();
		}
		if(filesys_ok() != 0) {
			printf(gettext("Not enough disk space\n"));
			exit_to_sh();
		}

		/* verify that the root disk is in the requested location */
		if(r_disk && strcmp(r_disk, disk_name(mp_info.dp)) != 0) {
			printf(gettext("Root mount point not on %s\n"), 
								r_disk);
			exit_to_sh();
		}

	} else {

		/* add swapfile space to root filesystem */
		if(pf_disk.swapfile != NULL) {
			set_swapfile_space(pf_disk, &verify);
		}

		/* use default partitioning */
		disk = disk_head;

		/* if no root disk is configured, use the 1st in the chain */
		if(!r_disk) {
			root_disk = disk_head;
			r_disk = disk_name(disk_head);
			disk = next_disk(disk);
		}

		/* setup requested filesystems */
		if(pf_disk.filesys != NULL) {
			config_size(pf_disk, &disk, verify, &swap);
		}

		/* configure the root disk if we haven't already done so */
		if(root_disk) {
			printf(gettext("Configuring disk %s\n"), disk_name(root_disk));
			init_disk(root_disk, D_DEFAULT);

			/* clear out unwanted mount points */
			for(i=0; i != num_nouse; i++) {
				if(find_mnt_pnt(nofs[i]->name, &mp_info) == 0)
					continue;
				set_size(mp_info.dp, mp_info.slice, 0);
				set_mnt_pnt(mp_info.dp, mp_info.slice, "");
			}

			/* if swap size was specified, set it if possible */
			if (swap != 0) {
				if(find_mnt_pnt(MNTTYPE_SWAP,&mp_info) != 0) {
					if(set_size(mp_info.dp,mp_info.slice,
								swap) != D_OK) {
						set_size(mp_info.dp, 
							mp_info.slice, 0);
						set_mnt_pnt(mp_info.dp, 
							mp_info.slice, "");
					} else
						swap = 0;
				}
			}

			/* configure non-standard filesystems if requested */
			if(num_fs != 0) {
				config_other_fs(root_disk);	
			}
		}
		
		/* if we don't have everything we need, continue configuring */
		while(filesys_ok() != 0) {
			if(disk && !strcmp(disk_name(disk), r_disk))
				disk = next_disk(disk);
			if (!disk || disk_name(disk) == (char *) NULL) {
				printf(gettext("Not enough disk space\n"));
				exit_to_sh();
			}
			printf(gettext("Configuring disk %s\n"), 
							disk_name(disk));
			init_disk(disk, D_DEFAULT);

			/* clear out unwanted mount points */
			for(i=0; i != num_nouse; i++) {
				if(find_mnt_pnt(nofs[i]->name, &mp_info) == 0)
					continue;
				set_size(mp_info.dp, mp_info.slice, 0);
				set_mnt_pnt(mp_info.dp, mp_info.slice, "");
			}

			/* if swap size was specified, set it if possible */
			if (swap != 0) {
				if(find_mnt_pnt(MNTTYPE_SWAP,&mp_info) != 0) {
					if(set_size(mp_info.dp,mp_info.slice,
								swap) != D_OK) {
						set_size(mp_info.dp, 
							mp_info.slice, 0);
						set_mnt_pnt(mp_info.dp, 
							mp_info.slice, "");
					} else
						swap = 0;
				}
			}

			/* configure non-standard filesystems if requested */
			if(num_fs != 0) {
				config_other_fs(disk);	
			}

			disk = next_disk(disk);
		}

		/* if swap size was specified, set it if possible */
		if ((swap != 0) && (find_mnt_pnt(MNTTYPE_SWAP,&mp_info) == 0)) {
			while(disk || disk_name(disk) != (char *) NULL) {
				if(root_disk && 
					   strcmp(disk_name(disk),r_disk) == 0)
					disk = next_disk(disk);
				init_disk(disk, D_NONE);
				if(set_size(disk, 0, swap) != D_OK) {
					if(num_fs != 0) 
						config_other_fs(disk);	
					disk = next_disk(disk);
					continue;
				}
				printf(gettext("Configuring disk %s\n"),
							disk_name(disk));
				set_mnt_pnt(disk, 0, MNTTYPE_SWAP);
				if(num_fs != 0) 
					config_other_fs(disk);	
				disk = next_disk(disk);
				swap = 0;
				break;
			} 
		} 
		if ((swap != 0) && (find_mnt_pnt(MNTTYPE_SWAP,&mp_info) == 0)) {
			printf(gettext("Not enough disk space\n"));
			exit_to_sh();
		}

		/* configure remaining filesystems */
		while(num_fs != 0 && disk && disk_name(disk) != NULL) {
			if(root_disk && strcmp(disk_name(disk),r_disk) == 0)
				disk = next_disk(disk);
			init_disk(disk, D_NONE);
			config_other_fs(disk);	
			disk = next_disk(disk);
		}	

		/* error if we haven't configured all of the requested slices */
		if(num_fs != 0) {
			printf(gettext("Not enough disk space\n"));
			exit_to_sh();
		}
	}

	pkg = NULL;

	/* cleanup from previous install */
	if (cleanup_from_prev_inst() != 0) {
		printf(gettext("Unable to cleanup from previous install\n"));
		exit_to_sh();
	}

	printf(gettext("Beginning system installation\n"));
	print_time_estimate();
	walklist(pf_gen.prod->packages, create_pkg_list);
	pf_gen.prod->next == NULL;
	pf_gen.prod->pkgs = pkg;
	ibe_sm(pf_gen.prod, get_all_arches(), disk_head, cfs, 1);
	cleanup();
	exit(0);
}



void
set_swapfile_space(struct profile_disk pf_disk, struct swapvfy **vfy)
{
	struct fs	*sfile;
	struct fs	*match;
	struct fs	*fs;
	int		i;
	int		kbyte;

	/* add swapfile space to root filesystem */
	swapfile = pf_disk.swapfile;
	*vfy = NULL;

	for(sfile = pf_disk.swapfile; sfile != NULL; sfile = sfile->next){
		match = NULL;
		/* find filesys that swapfile will be in */
		for(fs = pf_disk.filesys; fs != NULL; fs = fs->next) {
			/* don't bother to compare with 'standard' fs */
			for(i=0; i < N_LOCAL_FS; i++) {
				if(strcmp(fs->name, lfs[i].mnt_pt) == 0)
					break;
			}
			if(strcmp(fs->name, lfs[i].mnt_pt) == 0)
				continue;
	
			/* match to the closest non-std mount pt */
			if(strncmp(fs->name, sfile->name, strlen(fs->name)) 
									== 0) {
				if(!match || (strlen(match->name) < 
						strlen(fs->name)))
					match = fs;
			}
		}

		if(match != NULL) {
			/* need to verify size on 'all' later */
			if(strcmp(match->size, "all") == 0) {
				if((*vfy = (struct swapvfy*)xmalloc(
				     sizeof(struct swapvfy))) == NULL) {
					printf(gettext
					("Malloc failed, exiting\n"));
					exit_to_sh();
				}
				(*vfy)->filesys = match;
				(*vfy)->swapfile = sfile;
				(*vfy)->next = NULL;
				vfy = &((*vfy)->next);
			/* compare against specified size */
			} else if(atoi(match->size) < atoi(sfile->size)) {
				printf(
	 	    gettext("Swapfile is too large for specified partition\n"));
				exit_to_sh();
			}

		/* `standard` filesystem, add to size calculation */
		} else {
			/* add size to required filesys */
			for(i=N_LOCAL_FS; i > 0; i--) {
				if(strncmp(sfile->name, lfs[i-1].mnt_pt,
					  strlen(lfs[i-1].mnt_pt)) == 0) {
					kbyte =	atoi(sfile->size) * MBYTE/KBYTE;
					set_space_used(lfs[i-1].mnt_pt, 
					(get_space_used(lfs[i-1].mnt_pt) +
					kbyte));
					break;
				}
			}
		}
	}
}


void
config_size(struct profile_disk pf_disk, struct disk **dsk, 
		struct swapvfy *verify, int *swap)
{
	struct fs	*fs;
	struct swapvfy	*vfy;
	int		kbyte;
	int		i, j;
	struct disk     *disk;

	disk = *dsk;

	for(i=0; i < N_LOCAL_FS; i++)
		orig[i] = lfs[i].reqd;

	/* setup requested filesystems */
	for(fs = pf_disk.filesys; fs != NULL; fs = fs->next) {

		/* skip the root disk, this is special cased */
		if(disk && !strcmp(disk_name(disk), r_disk))
			disk = next_disk(disk);

		if (strcasecmp(fs->size, "all") == 0) {
			if(root_disk && strcmp(fs->name, "/") == 0) {
				printf(gettext("Configuring disk %s\n"),
						disk_name(root_disk));
				init_disk(root_disk, D_NONE);
				set_size(root_disk, 0, disk_size(root_disk));
				set_mnt_pnt(root_disk, 0, fs->name);
				root_disk = NULL;
			} else {
				/* verify swapfile size if specified */
				for(vfy = verify; vfy && vfy->filesys != fs;
							vfy = vfy->next)
					;
				if(vfy && vfy->filesys == fs) {
					if(disk_size(disk) < 
						     atoi(vfy->swapfile->size)){
						printf(
			gettext("swapfile %s won't fit on partition %s\n"), 
							vfy->swapfile->name,
							vfy->filesys->name);
						exit_to_sh();
					}
				}

				printf(gettext("Configuring disk %s\n"),
						disk_name(disk));
				init_disk(disk, D_NONE);
				set_size(disk, 0, disk_size(disk));
				set_mnt_pnt(disk, 0, fs->name);
				disk = next_disk(disk);
			}
		} else {
			if(!disk) {
				printf(gettext("Not enough disk space\n"));
				exit_to_sh();
			}

			/* set partition size to what was requested */
			/* ignore requests which are < reqd space */
			if(atoi(fs->size) == 0) {
				if((strcmp(fs->name, lfs[ROOT_FS].mnt_pt) != 0)
				||(strcmp(fs->name, lfs[SWAP_FS].mnt_pt) != 0))
					nofs[num_nouse++] = fs;
				else
					printf(
		 gettext("size of 0 is invalid for '/' and 'swap', ignored\n"));
			} else if (strcmp(fs->name, "swap") == 0) {
				*swap = atoi(fs->size);
			} else {
				kbyte =	atoi(fs->size) * MBYTE / KBYTE;
				for(i=0; i < N_LOCAL_FS; i++) {
					if(strcmp(fs->name, 
						    lfs[i].mnt_pt) == 0)
						break;
				}
				if(strcmp(fs->name, lfs[i].mnt_pt) 
								== 0) {
					if((unsigned int)get_space_used
						(fs->name) < kbyte)
						set_space_used(fs->name,
							kbyte);
				} else 
					afs[num_fs++] = fs;
			}
		}
	}
	/* loop thru unwanted filesystems and move the space required */
	for(i=0; i != num_nouse; i++) {
		for(j=0; j < N_LOCAL_FS; j++) {
			if(strcmp(nofs[i]->name, lfs[j].mnt_pt) == 0)
				break;
		}
		if(strcmp(nofs[i]->name, lfs[j].mnt_pt) == 0) {
			if(lfs[j].reqd == 0)
				continue;
			switch(j) {
			case USR_OWN_FS:
				if(lfs[USR_FS].reqd >= orig[USR_FS] +
							lfs[USR_OWN_FS].reqd ) {
					orig[USR_FS] = orig[USR_FS] 
							+ lfs[USR_OWN_FS].reqd;
					lfs[USR_OWN_FS].reqd = 0;
				} else if(lfs[USR_FS].reqd != 0) {
					orig[USR_FS] = orig[USR_FS] 
							+ lfs[USR_OWN_FS].reqd;
					lfs[USR_FS].reqd = orig[USR_FS];
					lfs[USR_OWN_FS].reqd = 0;
				} else if(lfs[ROOT_FS].reqd >= orig[ROOT_FS] +
							lfs[USR_OWN_FS].reqd ) {
					orig[ROOT_FS] = orig[ROOT_FS] 
							+ lfs[USR_OWN_FS].reqd;
					lfs[USR_OWN_FS].reqd = 0;
				} else if(lfs[ROOT_FS].reqd != 0) {
					orig[ROOT_FS] = orig[ROOT_FS] 
							+ lfs[USR_OWN_FS].reqd;
					lfs[ROOT_FS].reqd = orig[ROOT_FS];
					lfs[USR_OWN_FS].reqd = 0;
				} 
				break;
			case USR_FS:
				if(lfs[ROOT_FS].reqd >= orig[ROOT_FS] +
					   		lfs[USR_FS].reqd + 
							lfs[USR_OWN_FS].reqd ) {
					orig[ROOT_FS] = orig[ROOT_FS] +
					               lfs[USR_FS].reqd + 
						       lfs[USR_OWN_FS].reqd;
					lfs[USR_FS].reqd = 0;
					lfs[USR_OWN_FS].reqd = 0;
				} else {
					orig[ROOT_FS] = orig[ROOT_FS] +
					               lfs[USR_FS].reqd + 
						       lfs[USR_OWN_FS].reqd;
					lfs[ROOT_FS].reqd = orig[ROOT_FS];
					lfs[USR_FS].reqd = 0;
					lfs[USR_OWN_FS].reqd = 0;
				} 
				break;
			default:
				if(lfs[ROOT_FS].reqd >= orig[ROOT_FS] +
								lfs[j].reqd ) {
					orig[ROOT_FS] = orig[ROOT_FS] 
							+ lfs[j].reqd;
					lfs[j].reqd = 0;
				} else {
					orig[ROOT_FS] = orig[ROOT_FS] 
							+ lfs[j].reqd;
					lfs[ROOT_FS].reqd = orig[ROOT_FS];
					lfs[j].reqd = 0;
				} 
				break;
			}
		}
	}

	dsk = &disk;
}


void
config_other_fs(struct disk * disk)
{
	int	i;
	int	k;

	/* configure non-standard filesystems if requested */
	for(i=0; i != num_fs; i++) {
		if(afs[i] == NULL)
			continue;
		if(size(disk, free_hog(disk)) < atoi(afs[i]->size) )
			continue;
		for(k=0; k < 8 && size(disk, k) != 0; k++) 
			;
		if(k > 7)
			break;
		if(set_size(disk, k, atoi(afs[i]->size)) 
							!= D_OK)
			continue;
		if(set_mnt_pnt(disk, k, afs[i]->name) == D_OK)
			afs[i] = NULL;
	}	
	for(i=0; i != num_fs; i++) {
		if(afs[i] != NULL)
			break;
	}
	if(i == num_fs) 
		num_fs = 0;
}	

