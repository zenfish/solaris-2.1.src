#ifndef lint
static char rcsid[] = "@(#)install.c 1.7 92/04/30";
#endif

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <curses.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/errno.h>
#include <dirent.h>
#include "install.h"

static char *mpoint;		       /* dir where the cd is mounted */

static void
usage(void)
{
    (void) fprintf(stderr, "Usage: %s [ -m mount-point ] [ -e export_dir ]\n",
		   progname);
}

/*
 * check_existing_arch checks to see if the architecture has already been
 * installed on the machine and fills in the flags bits for each of the
 * individual modules
 */
static void
check_existing_arch(struct node *archnode)
{
    char        buf[BUFSIZE];
    struct node *p;

    /* initialize */
    archnode -> atype.arch_avail = 0;
    archnode -> atype.installed = 0;

    /* walk the list of modules and check which ones are installed */
    for (p = archnode -> atype.toc; p != NULL; p = p -> next) {
	(void) sprintf(buf, "%s/%s/%s", export_dir, p -> ptype -> location,
		       p -> ptype -> marker);
	if (isfile(buf)) {
	    if (strcmp(p -> name, "root") == 0 || strcmp(p -> name, "usr") == 0 ||
		strcmp(p -> name, "kvm") == 0)
		archnode -> atype.arch_avail++;
	    p -> ptype -> flags |= EXISTING;
	    archnode -> atype.installed++;
	}
    }
}

/*
 * get_toc reads the table of contents for an architecture from the cd and
 * fills in the toc list for the architecture
 */
static void
get_toc(char *mpoint, struct node *arch, struct mod_node **mod_listp)
{
    char        buf[BUFSIZE];
    char        name[BUFSIZE], pname[BUFSIZE];
    int         i, size;
    char       *p;
    FILE       *tocproc;
    struct node *tocnode;
    struct mod_node *tp;

    /* fill in the table of contents */
    (void) sprintf(buf, "%s %s%s/%s/%s_%s/%s", XDRTOC_CMD, mpoint,
		   CD_EXPORT_DIR, KVM_DIR, arch -> atype.u_kvm_arch,
		   arch -> atype.u_os_name, TOCFILE);
    if ((tocproc = popen(buf, "r")) == NULL)
	die("get_toc: couldn't open pipe `%s' for reading\n", buf);

    /* Vol File             Name       Size   Type	 */
    /* 1 253952              usr   26910720 tar 	 */

    while (fgets(buf, BUFSIZE, tocproc) != NULL) {
	if (atoi(buf) != 1)	       /* ignore things not on volume 1 */
	    continue;
	if (sscanf(buf, "%*d%*d%s%d%*s", pname, &size) != 2)
	    die("get_toc: error parsing toc\n");

	/* make a lower case copy of the name */
	(void) strcpy(name, pname);
	for (p = name; *p != '\0'; p++)
	    *p = tolower(*p);

	/* add the node to the list */
	tocnode = addnode(&arch -> atype.toc, name, PTYPE);

	/* find the defaults (if any) and fill in the rest */
	for (i = 0; defaults[i].name != NULL; i++)
	    if (strcmp(name, defaults[i].name) == 0)
		break;
	if (defaults[i].name != NULL) {
	    switch (defaults[i].location) {
	      case ROOT:
	      case SHARE:
		for (tp = *mod_listp; tp != NULL; tp = tp -> next)
		    if (strcmp(name, tp -> name) == 0)
			break;
		break;

	      case USR:
		for (tp = *mod_listp; tp != NULL; tp = tp -> next)
		    if (strcmp(name, tp -> name) == 0 &&
			strcmp(arch -> atype.usr_arch, tp -> usr_arch) == 0)
			break;
		break;

	      case KVM:
		tp = NULL;
		break;

	      default:
		die("get_toc: unknown location for ``%s''\n",
		    tocnode -> name);
	    }

	    /* if we didn't find a shared node, make a new one */
	    if (tp == NULL) {
		if ((tp = (struct mod_node *) malloc(sizeof(struct mod_node))) == NULL)
		    die("get_toc: malloc failed\n");

		/* put it in the list */
		tp -> next = *mod_listp;
		*mod_listp = tp;

		/* fill it in */
		if ((tp -> name = strdup(name)) == NULL)
		    die("get_toc: strdup failed\n");
		if (strcmp(pname, "root") == 0)
		    tp -> pname = "proto root";
		else {
		    if ((tp -> pname = strdup(pname)) == NULL)
			die("get_toc: strdup failed\n");
		}
		if ((tp -> usr_arch = strdup(arch -> atype.usr_arch)) == NULL)
		    die("get_toc: strdup failed\n");
		tp -> flags = AVAILABLE;
		tp -> size = size;
		tp -> priority = defaults[i].priority;
		tp -> marker = defaults[i].marker;

		switch (defaults[i].location) {
		  case ROOT:
		    (void) sprintf(buf, "%s/proto.root.%s", ROOT_DIR,
				   arch -> atype.os_name);
		    break;

		  case USR:
		    (void) sprintf(buf, "%s/%s.%s", USR_DIR,
			     arch -> atype.usr_arch, arch -> atype.os_name);
		    break;

		  case SHARE:
		    (void) sprintf(buf, "%s/%s", SHARE_DIR,
				   arch -> atype.os_name);
		    break;

		  case KVM:
		    (void) sprintf(buf, "%s/%s.%s", KVM_DIR,
			     arch -> atype.kvm_arch, arch -> atype.os_name);
		    break;
		}
		if ((tp -> location = strdup(buf)) == NULL)
		    die("get_toc: strdup failed\n");
	    }
	    tocnode -> ptype = tp;
	} else {
	    (void) fprintf(stderr, "%s: get_toc: unknown module `%s' ignored\n",
			   progname, name);
	}
    }
    (void) pclose(tocproc);
}

/*
 * get_arches reads the list of available arches from the cd and builds the
 * arch list.  It calls get_toc to fill in the table of contents for each of
 * the architectures and check_existing_arches to determine what if anything
 * has already been installed
 */
static struct node *
get_arches(char *mpoint)
{
    char        archname[BUFSIZE];
    char        buf[BUFSIZE];
    char       *startp, *endp;
    FILE       *archfile;
    struct node *p, *archlist = NULL;
    struct mod_node *mod_list = NULL;

    /*
     * read the avail_arches file from the cd and build the arch list
     */
    (void) sprintf(archname, "%s/%s", mpoint, ARCHFILE);
    if ((archfile = fopen(archname, "r")) == NULL)
	die("get_arches: couldn't open %s for reading\n", archname);

    while (fgets(buf, BUFSIZE, archfile) != NULL) {
	buf[strlen(buf) - 1] = '\0';   /* strip the newline */
	p = addnode(&archlist, buf, ATYPE);	/* add the node to the list */
	p -> atype.toc = NULL;
	p -> atype.installed = 0;

	/*
	 * split the name into pieces sun4.sun4m.sunos.4.1.1 -> (sun4, sun4m,
	 * sunos4.1.1)
	 */
	if ((endp = strchr(buf, '.')) == NULL)
	    die("get_arches: mal-formed arch line ``%s''\n", buf);
	*endp = '\0';
	if ((p -> atype.usr_arch = strdup(buf)) == NULL)
	    die("get_arches: strdup failed\n");
	p -> atype.u_usr_arch = dot_to_underscore(p -> atype.usr_arch);
	*endp = '.';
	startp = endp + 1;
	if ((endp = strchr(startp, '.')) == NULL)
	    die("get_arches: mal-formed arch line ``%s''\n", buf);
	*endp = '\0';
	if ((p -> atype.kvm_arch = strdup(startp)) == NULL)
	    die("get_arches: strdup failed\n");
	p -> atype.u_kvm_arch = dot_to_underscore(p -> atype.kvm_arch);
	*endp = '.';
	if ((p -> atype.os_name = strdup(endp + 1)) == NULL)
	    die("get_arches: strdup failed\n");
	p -> atype.u_os_name = dot_to_underscore(p -> atype.os_name);
    }
    (void) fclose(archfile);

    /*
     * Walk the arch list and determine which (if any) have already been
     * installed to some degree.  Also grab the table of contents and
     * initialize the rest of the structures we need
     */
    for (p = archlist; p != NULL; p = p -> next) {
	get_toc(mpoint, p, &mod_list);
	check_existing_arch(p);
    }

    /* return the finished arch list */
    return (archlist);
}

/*
 * fix_manual() puts the man pages in <exdir>/share/<release>/man.
 * The path that is in the tar archive points to ./share/man, 
 * which results in the install4x code putting the man pages in 
 * <exdir>/share/<release>/share/man. So we allow it to be extracted into the
 * bogus location by install_module(), and this routine takes a 
 * multi-faceted approach to try to get the man pages correctly installed.
 *
 *  After verifying that all the paths exist, we first try to use 'mv'
 *  to move the manX subdirectories to where they are supposed to go,
 *  if this works, we remove the extraneous share/man and share directories,
 *  and we are done, if this fails we fall back to using a cpio to move the
 *  files, then rm -r to clear the old tree, which is slow, and requires
 *  2X the space while install4x is running.  If all fails, we print an
 *  error.
 */
static void
fix_manual(struct mod_node *mod)
{
    char        buf[BUFSIZE];
    char        bad_dest[BUFSIZE];
    char        destination[BUFSIZE];
    char        real_destination[BUFSIZE];

    (void) sprintf(bad_dest, "%s/%s/share", export_dir, mod -> location);
    (void) sprintf(destination, "%s/%s", export_dir, mod -> location);
    (void) sprintf(real_destination, "%s/%s/man", export_dir, mod -> location);

    /* make sure the bad_dest exists */
    if (!isdir(bad_dest))
	    return;

    /* make sure the bad_dest/man exists */
    sprintf(buf, "%s/man", bad_dest);
    if (!isdir(buf))
	    return;

    /* make sure the destination exists */
    if (!isdir(destination))
	    return;

    /* make sure the real_destination exists */
    if (!isdir(real_destination)) {
	(void) unlink(real_destination);
	if (mkdir(real_destination, 0755) != 0) {
	    (void) printf("%s: fix_manual: mkdir %s failed\n",
			  progname, real_destination);
	    return;
	}
    }

    /* Now we try to first move things, much faster, no 2X space rqd. */
    (void) sprintf(buf, "(%s %s; %s share/man/* man)>/dev/null 2>&1",
		   CD_CMD, destination,
		   MV_CMD);

    if (system(buf) != 0) {
	/* If the move fails, then we use CPIO */
	(void) sprintf(buf,
		"(%s %s; %s man -depth -print | %s -pdlmuc %s)>/dev/null 2>&1",
		CD_CMD, bad_dest,
		FIND_CMD, CPIO_CMD, destination);
	if (system(buf) != 0) {
	    (void) printf("%s: fix_manual: ``%s'' failed\n", progname, buf);
	} else {
	    /* If CPIO was used and OK, we recursively clear the tree */
	    (void) sprintf(buf,
			"(%s %s; %s -rf share/man; %s share)>/dev/null 2>&1",
			CD_CMD, destination,
			RM_CMD,
			RMDIR_CMD);
	    if (system(buf) != 0) {
		(void) printf("%s: fix_manual: ``%s'' failed\n", progname, buf);
	    }
	}
    } else {
	/* If we used the move method, then we use rmdir's to clean up */
	(void) sprintf(buf, "(%s %s; %s share/man share)>/dev/null 2>&1",
			CD_CMD, destination,
			RMDIR_CMD);
	if (system(buf) != 0) {
	    (void) printf("%s: fix_manual: ``%s'' failed\n", progname, buf);
	}
    }
}

/*
 * install_module() un-tars the requested module from the cd into the correct
 * place in the /export tree
 */
static void
install_module(struct mod_node *mod)
{
    char       *tar_dir;
    char        buf[BUFSIZE];
    char        source[BUFSIZE];
    char        destination[BUFSIZE];

    (void) sprintf(source, "%s/%s", CD_EXPORT_DIR, mod -> location);
    (void) sprintf(destination, "%s/%s", export_dir, mod -> location);

    /* make sure the destination exists */
    if (!isdir(destination)) {
	(void) unlink(destination);
	if (mkdir(destination, 0755) != 0) {
	    (void) printf("%s: install_module: mkdir %s failed\n",
			  progname, destination);
	    return;
	}
    }
    /* print a warm fuzzy message */
    (void) printf("\nInstalling module `%s' [size: %dK]\n", mod -> pname,
		  mod -> size / 1024);
    (void) printf("\tin directory %s ...\n", destination);

    tar_dir = dot_to_underscore(source);

    if (strcmp(mod -> name, "root") == 0)
	(void) sprintf(buf, "%s %s; %s xpf %s%s", CD_CMD,
		       destination, TAR_CMD, mpoint, tar_dir);
    else 
	(void) sprintf(buf, "%s %s; %s xpf %s%s/%s", CD_CMD,
		       destination, TAR_CMD, mpoint, tar_dir, mod -> name);
    (void) free(tar_dir);
    if (system(buf) != 0) {
	(void) printf("%s: install_module: ``%s'' failed\n", progname, buf);
    }
    /* See comment at the beginning of fix_manual() */
    if (strcmp(mod -> name, "manual") == 0)
	fix_manual(mod);
}

/*
 * update_tftpboot() copies the boot program for the architecture from the
 * /export/exec/kvm/arch.os/stand directory to /tftpboot
 */
static void
update_tftpboot(struct node *arch)
{
    char        buf[BUFSIZE];

    if (!isdir(TFTPBOOT)) {
	(void) unlink(TFTPBOOT);
	if (mkdir(TFTPBOOT, 0755) != 0) {
	    (void) printf("%s: update_tftpboot: mkdir %s failed\n",
			  progname, TFTPBOOT);
	    return;
	}
    }
    (void) sprintf(buf, "%s %s/%s/%s.%s/stand/boot.%s %s/boot.%s.%s", CP_CMD,
	 export_dir, KVM_DIR, arch -> atype.kvm_arch, arch -> atype.os_name,
		   arch -> atype.kvm_arch, TFTPBOOT, arch -> atype.kvm_arch,
		   arch -> atype.os_name);
    (void) printf("\nInstalling %s boot binary in %s ...\n",
		  arch -> atype.kvm_arch, TFTPBOOT);
    if (system(buf) != 0) {
	(void) printf("%s: update_tftpboot: ``%s'' failed\n", progname, buf);
    }
}

/*
 * make a separate proto root directory under the kvm directory for
 * create_root to use to put the arch specific stuff in the new root
 */
static void
fix_spooled_root(struct node *arch)
{
    char        buf[BUFSIZE];
    char        opath[BUFSIZE];
    char        npath[BUFSIZE];
    char        proto_dir[BUFSIZE];
    DIR        *dp;
    struct dirent *ent;
    extern int  errno;

    (void) printf("\nInstalling spooled root for %s arch ...\n",
		  arch -> atype.kvm_arch);

    (void) sprintf(proto_dir, "%s/%s/%s.%s/proto.root", export_dir,
		   KVM_DIR, arch -> atype.kvm_arch, arch -> atype.os_name);
    if (!isdir(proto_dir)) {
	(void) unlink(proto_dir);
	if (mkdir(proto_dir, 0755) != 0) {
	    (void) printf("%s: fix_spooled_root: mkdir %s failed\n",
			  progname, proto_dir);
	    return;
	}
    }
    (void) sprintf(buf, "%s/sbin", proto_dir);
    if (!isdir(buf)) {
	(void) unlink(buf);
	if (mkdir(buf, 0755) != 0) {
	    (void) printf("%s: fix_spooled_root: mkdir %s failed\n",
			  progname, buf);
	    return;
	}
    }
    /* copy hostname */
    (void) sprintf(opath, "%s/%s/%s.%s/bin/hostname", export_dir, USR_DIR,
		   arch -> atype.usr_arch, arch -> atype.os_name);
    (void) sprintf(npath, "%s/sbin/hostname", proto_dir);
    (void) sprintf(buf, "%s %s %s", CP_CMD, opath, npath);
    if (system(buf) != 0 && errno != EEXIST)
	(void) printf("%s: fix_spooled_root: %s failed\n", progname, buf);

    /* link vmunix */
    (void) sprintf(opath, "%s/%s/%s.%s/stand/vmunix", export_dir, KVM_DIR,
		   arch -> atype.kvm_arch, arch -> atype.os_name);
    (void) sprintf(npath, "%s/vmunix", proto_dir);
    if (link(opath, npath) != 0 && errno != EEXIST) {
	(void) printf("%s: fix_spooled_root: ln %s %s failed\n",
		      progname, opath, npath);
    }
    /* link kadb */
    (void) sprintf(opath, "%s/%s/%s.%s/stand/kadb", export_dir, KVM_DIR,
		   arch -> atype.kvm_arch, arch -> atype.os_name);
    (void) sprintf(npath, "%s/kadb", proto_dir);
    if (link(opath, npath) != 0 && errno != EEXIST) {
	(void) printf("%s: fix_spooled_root: ln %s %s failed\n",
		      progname, opath, npath);
    }
    /* link sh */
    (void) sprintf(opath, "%s/%s/%s.%s/stand/sh", export_dir, KVM_DIR,
		   arch -> atype.kvm_arch, arch -> atype.os_name);
    (void) sprintf(npath, "%s/sbin/sh", proto_dir);
    if (link(opath, npath) != 0 && errno != EEXIST) {
	(void) printf("%s: fix_spooled_root: ln %s %s failed\n",
		      progname, opath, npath);
    }
    /* link sbin */
    (void) sprintf(buf, "%s/%s/%s.%s/boot", export_dir, KVM_DIR,
		   arch -> atype.kvm_arch, arch -> atype.os_name);
    if ((dp = opendir(buf)) == NULL) {
	(void) printf("%s: fix_spooled_root: opendir %s failed\n",
		      progname, buf);
	return;
    }
    while ((ent = readdir(dp)) != NULL) {
	(void) sprintf(opath, "%s/%s/%s.%s/boot/%s", export_dir, KVM_DIR,
	      arch -> atype.kvm_arch, arch -> atype.os_name, ent -> d_name);
	if (isdir(opath))
	    continue;
	(void) sprintf(npath, "%s/sbin/%s", proto_dir, ent -> d_name);
	if (link(opath, npath) != 0 && errno != EEXIST) {
	    (void) printf("%s: fix_spooled_root: ln %s %s failed\n",
			  progname, opath, npath);
	}
    }
    (void) closedir(dp);
}

#define FOUND_USR	0x1
#define FOUND_KVM	0x2
#define FOUND_SHARE	0x4
#define FOUND_ROOT	0x8
#define FOUND_XROOT	0x10
#define FOUND_PROOT	0x20

static void
update_softinfo(struct node *arch)
{
    int         flags = 0;
    char       *cp;
    char        buf[BUFSIZE], inbuf[BUFSIZE];
    char        tname[BUFSIZE], sname[BUFSIZE], version[BUFSIZE];
    char       *usr_buf, *kvm_buf, *share_buf, *root_buf, *xroot_buf, *proot_buf;
    FILE       *sfile, *tfile;
    struct node *p;

    /* figure out the ROOT= line */
    for (p = arch -> atype.toc; p != NULL; p = p -> next)
	if (strcmp(p -> ptype -> name, "root") == 0)
	    break;
    if (p == NULL) {
	(void) printf("%s: update_softinfo: no root module!\n", progname);
	return;
    }
    (void) sprintf(buf, "ROOT=all.all:reqd,%d,xxx\n", p -> ptype -> size / 1024);
    if ((xroot_buf = strdup(buf)) == NULL) {
	(void) printf("%s: update_softinfo: strdup failed\n", progname);
	return;
    }
    cp = strchr(arch -> atype.os_name, '.');
    (void) strcpy(version, cp + 1);
    (void) sprintf(sname, "%s/sunos_%s", SOFTINFO_DIR, version);

    if (isfile(sname)) {
	(void) strcpy(tname, sname);
	(void) strcat(tname, ".tmp");

	/* set up the things we're looking for */
	(void) sprintf(buf, "USR_PATH=%s.all:%s/%s/%s.%s\n",
		       arch -> atype.usr_arch, export_dir, USR_DIR,
		       arch -> atype.usr_arch, arch -> atype.os_name);
	if ((usr_buf = strdup(buf)) == NULL) {
	    (void) printf("%s: update_softinfo: strdup failed\n", progname);
	    return;
	}
	(void) sprintf(buf, "KVM_PATH=%s.%s:%s/%s/%s.%s\n",
		       arch -> atype.usr_arch, arch -> atype.kvm_arch,
		       export_dir, KVM_DIR, arch -> atype.kvm_arch,
		       arch -> atype.os_name);
	if ((kvm_buf = strdup(buf)) == NULL) {
	    (void) printf("%s: update_softinfo: strdup failed\n", progname);
	    return;
	}
	(void) sprintf(buf, "SPOOLED_ROOT=%s.%s:%s/%s/%s.%s/proto.root\n",
		       arch -> atype.usr_arch, arch -> atype.kvm_arch,
		       export_dir, KVM_DIR, arch -> atype.kvm_arch,
		       arch -> atype.os_name);
	if ((proot_buf = strdup(buf)) == NULL) {
	    (void) printf("%s: update_softinfo: strdup failed\n", progname);
	    return;
	}
	(void) sprintf(buf, "SPOOLED_ROOT=all.all:%s/%s/proto.root.%s\n",
		       export_dir, ROOT_DIR, arch -> atype.os_name);
	if ((root_buf = strdup(buf)) == NULL) {
	    (void) printf("%s: update_softinfo: strdup failed\n", progname);
	    return;
	}
	(void) sprintf(buf, "SHARE_PATH=all.all:%s/%s/%s\n",
		       export_dir, SHARE_DIR, arch -> atype.os_name);
	if ((share_buf = strdup(buf)) == NULL) {
	    (void) printf("%s: update_softinfo: strdup failed\n", progname);
	    return;
	}
	if ((sfile = fopen(sname, "r")) == NULL) {
	    (void) printf("%s: update_softinfo: open of `%s' failed\n",
			  progname, sname);
	    return;
	}
	if ((tfile = fopen(tname, "w")) == NULL) {
	    (void) printf("%s: update_softinfo: open of `%s' failed\n",
			  progname, tname);
	    (void) fclose(sfile);
	    return;
	}
	while (fgets(inbuf, BUFSIZE, sfile) != NULL) {
	    /* copy the line to the output */
	    (void) fprintf(tfile, inbuf);

	    /* look for the things we want to see */
	    if (strcmp(inbuf, usr_buf) == 0)
		flags |= FOUND_USR;
	    else if (strcmp(inbuf, kvm_buf) == 0)
		flags |= FOUND_KVM;
	    else if (strcmp(inbuf, proot_buf) == 0)
		flags |= FOUND_PROOT;
	    else if (strcmp(inbuf, share_buf) == 0)
		flags |= FOUND_SHARE;
	    else if (strcmp(inbuf, root_buf) == 0)
		flags |= FOUND_ROOT;
	    else if (strncmp(inbuf, "ROOT=all.all:reqd,", 18) == 0)
		flags |= FOUND_XROOT;
	}
	(void) fclose(sfile);

	if (!(flags & FOUND_USR))
	    (void) fprintf(tfile, usr_buf);
	if (!(flags & FOUND_KVM))
	    (void) fprintf(tfile, kvm_buf);
	if (!(flags & FOUND_PROOT))
	    (void) fprintf(tfile, proot_buf);
	if (!(flags & FOUND_ROOT))
	    (void) fprintf(tfile, root_buf);
	if (!(flags & FOUND_XROOT))
	    (void) fprintf(tfile, xroot_buf);
	if (!(flags & FOUND_SHARE))
	    (void) fprintf(tfile, share_buf);
	(void) free(usr_buf);
	(void) free(kvm_buf);
	(void) free(root_buf);
	(void) free(share_buf);
	(void) free(proot_buf);

	(void) fclose(tfile);

	if (unlink(sname) < 0) {
	    (void) printf("%s: update_softinfo: unlink of `%s' failed\n",
			  progname, sname);
	    return;
	}
	if (rename(tname, sname) < 0) {
	    (void) printf("%s: update_softinfo: rename `%s' to `%s' failed\n",
			  progname, tname, sname);
	    return;
	}
    } else {
	if ((sfile = fopen(sname, "w")) == NULL) {
	    (void) printf("%s: update_softinfo: open of `%s' failed\n",
			  progname, sname);
	    return;
	}
	(void) fprintf(sfile, "OS=sunos\n");
	(void) fprintf(sfile, "VERSION=%s\n", version);
	(void) fprintf(sfile, "USR_PATH=%s.all:%s/%s/%s.%s\n",
		       arch -> atype.usr_arch, export_dir, USR_DIR,
		       arch -> atype.usr_arch, arch -> atype.os_name);
	(void) fprintf(sfile, "KVM_PATH=%s.%s:%s/%s/%s.%s\n",
		       arch -> atype.usr_arch, arch -> atype.kvm_arch,
		       export_dir, KVM_DIR, arch -> atype.kvm_arch,
		       arch -> atype.os_name);
	(void) fprintf(sfile, "SPOOLED_ROOT=%s.%s:%s/%s/%s.%s/proto.root\n",
		       arch -> atype.usr_arch, arch -> atype.kvm_arch,
		       export_dir, KVM_DIR, arch -> atype.kvm_arch,
		       arch -> atype.os_name);
	(void) fprintf(sfile,
		       "SPOOLED_ROOT=all.all:%s/%s/proto.root.%s\n",
		       export_dir, ROOT_DIR, arch -> atype.os_name);
	(void) fprintf(sfile, "SHARE_PATH=all.all:%s/%s/%s\n",
		       export_dir, SHARE_DIR, arch -> atype.os_name);
	(void) fprintf(sfile, xroot_buf);
	(void) fclose(sfile);

    }
    (void) free(xroot_buf);
}

/*
 * fix_share() ensures that everything loaded under
 * /export/exec/arch.os/share gets properly moved to /export/share/os
 */
static void
fix_share(struct node *arch)
{
    char        buf[BUFSIZE], share[BUFSIZE], usr_share[BUFSIZE];

    /* set up the directory names */
    (void) sprintf(share, "%s/%s/%s", export_dir, SHARE_DIR,
		   arch -> atype.os_name);
    (void) sprintf(usr_share, "%s/%s/%s.%s/share", export_dir, USR_DIR,
		   arch -> atype.usr_arch, arch -> atype.os_name);

    /* if there is nothing to move - we're done */
    if (!isdir(usr_share))
	return;

    /* make sure the share directory exists */
    if (!isdir(share)) {
	(void) unlink(share);
	if (mkdir(share, 0755) != 0) {
	    (void) printf("%s: fix_share: mkdir %s failed\n", progname, share);
	    return;
	}
    }
    /* tar the files from one directory to the other */
    (void) sprintf(buf, "%s %s; %s cf - . | (%s %s; %s xpf -)",
		   CD_CMD, usr_share, TAR_CMD, CD_CMD, share, TAR_CMD);
    if (system(buf) != 0) {
	(void) printf("%s: fix_share: ``%s'' failed\n", progname, buf);
	return;
    }
    /* remove the originals */
    (void) sprintf(buf, "%s -rf %s/*", RM_CMD, usr_share);
    if (system(buf) != 0) {
	(void) printf("%s: fix_share: ``%s'' failed\n", progname, buf);
    }
}

/*
 * load_modules() loads the requested modules and updates the
 * /var/sadm/softinfo files
 */
void
load_modules(struct node *archlist)
{
    struct node *p, *q;

    /* make sure export_dir/{share,exec,exec/kvm} exist */
    if (isdir(export_dir)) {
	char        buf[BUFSIZE];

	(void) sprintf(buf, "%s/%s", export_dir, SHARE_DIR);
	if (!isdir(buf) && mkdir(buf, 0755) != 0) {
	    (void) printf("%s: load_modules: mkdir %s failed\n", progname,
			  buf);
	    return;
	}
	(void) sprintf(buf, "%s/%s", export_dir, USR_DIR);
	if (!isdir(buf) && mkdir(buf, 0755) != 0) {
	    (void) printf("%s: load_modules: mkdir %s failed\n", progname,
			  buf);
	    return;
	}
	(void) sprintf(buf, "%s/%s", export_dir, KVM_DIR);
	if (!isdir(buf) && mkdir(buf, 0755) != 0) {
	    (void) printf("%s: load_modules: mkdir %s failed\n", progname,
			  buf);
	    return;
	}
    }
    for (p = archlist; p != NULL; p = p -> next) {
	for (q = p -> atype.toc; q != NULL; q = q -> next) {
	    if (q -> ptype -> flags & INSTALLME) {
		/* add the module */
		install_module(q -> ptype);

		q -> ptype -> flags ^= INSTALLME;	/* turn off INSTALLME */

		/*
		 * install boot programs in /tftpboot and set up the arch
		 * specific spooled_root if necessary
		 */
		if (strcmp(q -> name, "kvm") == 0) {
		    update_tftpboot(p);
		    fix_spooled_root(p);
		}
	    }
	}
    }

    /* update in-core status and fix everything up */
    (void) printf("\nUpdating server databases ...\n");
    for (p = archlist; p != NULL; p = p -> next) {
	check_existing_arch(p);
	fix_share(p);
	if (p -> atype.arch_avail >= 3)
	    update_softinfo(p);
    }
}

main(int argc, char *argv[])
{
    int         c;
    struct node *archlist;
    extern char *optarg;

    progname = argv[0];

    /* check to ensure we are root */
    if (getuid() != 0)
	die("this program must be run as root\n");

    /* parse args */
    mpoint = export_dir = NULL;
    while ((c = getopt(argc, argv, "m:e:")) != EOF) {
	switch (c) {
	  case 'm':
	    mpoint = optarg;
	    break;
	  case 'e':
	    export_dir = optarg;
	    break;
	  case '?':
	    usage();
	    exit(1);
	}
    }

    /* make sure we have a big enough window */
    setup();			       /* set up curses */
    if (LINES < 24 || COLS < 80) {
	/* Note that the order of fprintf and cleanup is important; */
	/* if you printf AFTER cleanup, the message might not appear */

	(void) fprintf(stderr,
	       "The screen must have at least 24 rows and 80 columns.\n\r");
	(void) fprintf(stderr,
		       "Your current screen has %d rows and %d columns.\n\r",
		       LINES, COLS);
	cleanup(1);
    }
    /* get an answer if we didn't get the arguments */
    if (mpoint == NULL || export_dir == NULL) {
	cleanup(0);		       /* turn off curses */
	if (mpoint == NULL) {
	    mpoint = prompt(
		     "Enter name of directory where the 4.1* cd is mounted",
			    DEF_MPOINT);
	}
	if (export_dir == NULL)
	    export_dir = prompt("Enter name of export directory", CD_EXPORT_DIR);
	setup();		       /* set up curses again */
    }
    /* get old and new architecture information */
    archlist = get_arches(mpoint);

    /* process menus */
    do_menu(archlist);
}
