/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident	"@(#)load.c 1.21 92/06/22"

#include "software.h"
#include "ui.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mount.h>
#include <sys/cdio.h>
#include <sys/fstyp.h>
#include <sys/fsid.h>
#include <sys/stat.h>
#ifndef SVR4
#include <memory.h>
#include <sun/dklabel.h>
#include <ufs/fs.h>
#else
#include <sys/dklabel.h>
#include <sys/fs/ufs_fs.h>
#endif
#include <dirent.h>
#include <unistd.h>

#define	PAGER_DEFAULT	"/bin/more"
#define	PSVIEW_DEFAULT	"pageview"

#define	INSTDIR		"/var/sadm"

static char	*sadmdir = INSTDIR;

List	*avail_mods;		/* hashed list of available modules */

Media	*avail_media;		/* list of media/directories we have read */
Media	*inst_media;		/* list of installed packages */

static Media *current;		/* currently loaded media */

/*
 * local definitions
 */
#ifdef __STDC__
static Media	*new_media(MediaType, char *, char *, char *, char *, char *);
static void	free_media(Media *);
static void	link_media(Media *);
static Modlist	*new_modlist(Media *);
static void	new_hash(List *, Module *);
static void	doumount(char *, char *, char *, int);
static int	ispackage(char *, char *);
static int	is4x(char *, char *);
static void	load_package(Media *, char *, char *);
static void	linkmod(Modlist	**, Modlist *);
static void	load_pkginfo(Module *, char *, char *, char *);
static void	freefile(File *);
static void	load_pkgmap(Module *, char *, char *, char *);
static void	load_cluster(Module *, char *, char *);
static void	load_4x(Media *, char *, char *);
static void	load_contents(Media *);
static void	load_toc(Media *);
static int	load_dir(Media *, char *);
static File	*crackfile(char *, FileType);
#else
static Media	*new_media();
static void	free_media();
static void	link_media();
static Modlist	*new_modlist();
static void	new_hash();
static void	doumount();
static int	ispackage();
static int	is4x();
static void	load_package();
static void	linkmod();
static void	load_pkginfo();
static void	freefile();
static void	load_pkgmap();
static void	load_cluster();
static void	load_4x();
static void	load_contents();
static void	load_toc();
static int	load_dir();
static File	*crackfile();
#endif

void
#ifdef __STDC__
software_init(void)
#else
software_init()
#endif
{
	begin_wait("Determining what is installed on your system");

	(void) init_fs_list();

	avail_mods = getlist();
	(void) load_installed(thishost);
	end_wait();

	/*
	 * If user specified an initial directory,
	 * try to load from it.  If unsuccessful,
	 * reset initial directory to null.
	 */
	if (device_name != (char *)0 && load_media(MOUNTED_FS, thishost,
	    (char *)0, device_name, (char *)0, (char *)0) == (Media *)0)
		device_name = (char *)0;
}

/*
 * new_media() -- Called when a new piece of media is
 *	loaded.  Returns pointer to new media or existing
 *	entry if already on the media list.
 */
static Media *
new_media(type, host, device, dir, volume, basedir)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	char	*basedir;
{
	Media	*mp;
	char	dirbuf[BUFSIZ];

	mp = find_media(type, host, device, dir, volume, basedir);
	if (mp == (Media *)0) {
		mp = (Media *)xmalloc(sizeof (Media));
		mp->med_type = type;
		mp->med_status = 0;
		mp->med_host = xstrdup(host);
		mp->med_device = xstrdup(device);
		if (dir && realpath(dir, dirbuf))
			mp->med_dir = xstrdup(dirbuf);
		else if (dir && dir[0] != '/') {
			if (getcwd(dirbuf, sizeof (dirbuf)) == (char *)0)
				die(
			    "PANIC:  cannot get current working directory!\n");
			(void) strcat(dirbuf, "/");
			(void) strcat(dirbuf, dir);
			mp->med_dir = xstrdup(dirbuf);
		} else
			mp->med_dir = xstrdup(dir);
		mp->med_volume = xstrdup(volume);
		if (basedir == (char *)0)
			mp->med_basedir[0] = '\0';
		else
			(void) strcpy(mp->med_basedir, basedir);
		mp->med_contents = (Modlist *)0;
		mp->med_last = (Modlist *)0;
		mp->med_next = (Media *)0;
		mp->med_hash = (List *)0;
	}
	return (mp);
}

static void
free_media(media)
	Media	*media;
{
	xfree((void *)media->med_host);
	xfree((void *)media->med_device);
	xfree((void *)media->med_dir);
	xfree((void *)media->med_volume);
	xfree((void *)media);
}

static void
link_media(media)
	Media	*media;
{
	if (media->med_type == INSTALLED) {
		if (media->med_next == (Media *)0) {
			/*
			 * See if already linked in
			 */
			register Media *mp;

			for (mp = inst_media; mp; mp = mp->med_next)
				if (mp == media)
					return;
		}
		media->med_next = inst_media;
		inst_media = media;
	} else {
		media->med_next = avail_media;
		avail_media = media;
	}
}

Media *
find_media(type, host, device, dir, volume, basedir)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	char	*basedir;
{
	Media	*mp;

	for (mp = (type == INSTALLED ? inst_media : avail_media);
	    mp != (Media *)0; mp = mp->med_next) {
		/*
		 * For MOUNTED_FS, we'll match any type
		 * as long as the directories match.
		 * This way we can pick up an attempt to
		 * load from a directory that happens to
		 * be a mount point, say.
		 */
		if (type != ANYTYPE && type != MOUNTED_FS &&
		    mp->med_type != type)
			continue;	/* types don't match */
		if (mp->med_dir && dir && strcmp(mp->med_dir, dir) != 0)
			continue;	/* directories don't match */
		if (mp->med_volume && volume &&
		    strcmp(mp->med_volume, volume) != 0)
			continue;	/* volume names don't match */
		if (mp->med_device && device &&
		    strcmp(mp->med_device, device) != 0)
			continue;	/* device names don't match */
		if (mp->med_host && host && strcmp(mp->med_host, host) != 0)
			continue;	/* hosts don't match */
		if (mp->med_basedir[0] && basedir &&
		    strcmp(mp->med_basedir, basedir) != 0)
			continue;	/* base dirs don't match */
		/*
		 * List entry matches parameters -- found
		 * piece of media we're looking for.
		 */
		break;
	}
	return (mp);
}

/*
 * new_modlist() -- Called when a new module is loaded.
 *	Returns pointer to new module list element.
 */
static Modlist *
new_modlist(media)
	Media	*media;		/* media this package lives on */
{
	Modlist	*newlist;
	Module	*new;

	newlist = (Modlist *)xmalloc(sizeof (Modlist));
	newlist->ml_data = (Module *)xmalloc(sizeof (Module));
	newlist->ml_next = (Modlist *)0;
	new = newlist->ml_data;
	(void) memset((char *)new, 0, sizeof (Module));
	new->media = media;
	return (newlist);
}

static void
new_hash(list, mod)
	List	*list;
	Module	*mod;
{
	Node	*tnode;
	char	*key;

	/*
	 * keys must be unique -- we use two: a combination
	 * of id, arch, and version, and the directory name.
	 * Note that it is important the keys be allocated
	 * separately because the hash node destruction
	 * routines free them.
	 */
	tnode = getnode();
	tnode->key = xstrdup(mod->hash_name);
	tnode->data = (void *)mod;
	(void) addnode(list, tnode);

	tnode = getnode();
	tnode->key = xstrdup(mod->dir_name);
	tnode->data = (void *)mod;
	(void) addnode(list, tnode);

	/*
	 * Alias for wild-carded version, so we can match
	 * available software and installed software for
	 * load status regardless of versions.
	 */
	key = hashname(mod->short_name, mod->arch, (char *)0);
	if (findnode(list, key) == (Node *)0) {
		tnode = getnode();
		tnode->key = xstrdup(key);
		tnode->data = (void *)mod;
		(void) addnode(list, tnode);
	}
}

Media *
#ifdef __STDC__
current_media(void)
#else
current_media()
#endif
{
	return (current);
}

/*
 * Returns media descriptor of mounted CD
 */
/*ARGSUSED*/
Media *
mount_media(type, host, device, dir, volume, basedir, contents)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	char	*basedir;
	char	*contents;
{
	char	*loaded;
	Media	*md = (Media *)0;
	int	status = 1;

	/*
	 * See what's currently in the drive.  If something
	 * is there we unload it if either we specified no
	 * volume name or the name we specified doesn't match
	 * what's in the drive.
	 */
	loaded = load_label(host, device);
	if (loaded != (char *)0 &&
	    (volume == (char *)0 || strcmp(loaded, volume))) {
		unload_media(type, host, device, dir, loaded, (char *)0);
		loaded = (char *)0;
	}

	/*
	 * Ask the user to put in a disk.  We do this until
	 * we either get the disk we want, or the user tells
	 * us to abort.
	 * NB:  When no volume name is specified, we stop when
	 * the user puts in any disk.
	 */
	if (loaded == (char *)0) {
		while (md == (Media *)0) {
			status = ask_for_mount(host, device, volume, contents);
			if (status == 0)
				break;
			loaded = load_label(host, device);
			if (volume && loaded && strcmp(volume, loaded)) {
				unload_media(type,	/* wrong disk */
					host, device, dir, loaded, (char *)0);
			}
			md = load_media(
				type, host, device, dir, loaded, basedir);
		}
	} else
		md = find_media(type, host, device, dir, loaded, basedir);

	return (md);
}

Media *
load_media(type, host, device, dir, volume, basedir)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	char	*basedir;
{
	char	buf[2000];
	Media	*media;
	Modlist	*mlp;
	int	status;

	if (type == CDROM) {
		status = mount_fs(device, dir, "hsfs");
		if (status < 0 && errno == EINVAL)
			status = mount_fs(device, dir, "ufs");
		if (status < 0) {
			switch (errno) {
			case EBUSY:
				asktoproceed(
			"Your attempt to mount `%s' on `%s' has failed.\n\
One or both of the device or mount point are already in use.\n\
See mount(1M) for further information.\n",
				    device, dir);
				break;
			case ENXIO:
				asktoproceed(
			"Your attempt to mount `%s' on `%s' has failed.\n\
There does not appear to be a disk caddy inserted in the drive.\n",
				    device, dir);
				break;
			case EINVAL:
				asktoproceed(
			"Your attempt to mount `%s' on `%s' has failed.\n\
Disk partition `%s' is not formatted with a ufs or hsfs file system.\n",
				    device, dir);
				break;
			default:
				asktoproceed(
		"Your attempt to mount `%s' on `%s' has failed:\n        %s.\n",
					device, dir, strerror(errno));
				break;
			}
			return ((Media *)0);
		}
	}
	/*
	 * Allocate media structure.  If we've seen this
	 * piece of media before, its contents list will
	 * be non-NULL and we don't have to do anything
	 * this time.
	 */
	media = new_media(type, host, device, dir, volume, basedir);
	LOAD(media->med_status);
	current = media;
	if (media->med_contents != (Modlist *)0)
		return (media);

	dir = media->med_dir;	/* may have converted relative to absolute */

	if (type == MOUNTED_FS)
		(void) sprintf(buf,
		    "Examining the software available in directory `%s'",
			dir);
	else
		(void) sprintf(buf,
		    "Examining the software available on CD-ROM device `%s'",
			device);

	begin_wait(buf);

	load_toc(media);

	if (load_dir(media, ".") < 0) {

		end_wait();

		if (media->med_type == CDROM) {
			asktoproceed(
			    "The CD-ROM `%s' mounted on `%s' does not appear\n\
to contain a file system!\n",
				device, dir);
			unload_media(CDROM, host,
				device, dir, (char *)0, (char *)0);
		} else {
			asktoproceed("Cannot open directory `%s':  %s\n",
				dir, strerror(errno));
		}
		free_media(media);
		current = (Media *)0;
		return ((Media *)0);
	}

	/*
	 * Now that we have all the modules,
	 * do the cluster-specific stuff.
	 */
	for (mlp = media->med_contents; mlp; mlp = mlp->ml_next) {
		if (mlp->ml_data->type == CLUSTER)
			load_cluster(mlp->ml_data,
			    media->med_dir, mlp->ml_data->dir_name);
	}

	end_wait();

	if (media->med_contents == (Modlist *)0) {
		if (media->med_type == CDROM && device != (char *)0)
			/*
			 * We'll leave it mounted anyway, and allow the
			 * user to use the change directory command to
			 * manually locate software on the CD.
			 */
			asktoproceed(
		    "Note:  The CD-ROM `%s' mounted on `%s'\n\
does not contain any installable software.\n",
				device, dir);
		else {
			asktoproceed(
		    "Note:  The directory `%s' does not contain\n\
any installable software.\n",
				dir);
			free_media(media);
			return ((Media *)0);
		}
	}
	link_media(media);
	return (media);
}

/*
 * Unload/unmount media from host/device or from dir
 */
/*ARGSUSED*/
void
unload_media(type, host, device, dir, volume, basedir)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	char	*basedir;
{
	Media	*mp;

	if (host == (char *)0)
		host = thishost;

	for (mp = avail_media; mp != (Media *)0; mp = mp->med_next) {
		if (!ISLOADED(mp->med_status) || mp->med_type == MOUNTED_FS)
			continue;
		/*
		 * See if we're trying to unmount all
		 * mounted devices.  This occurs on exit.
		 */
		if (device == (char *)0 && dir == (char *)0 &&
		    mp->med_type == CDROM) {
			doumount(mp->med_host, mp->med_device, mp->med_dir,
				eject_on_exit);
			(void) rm_directory(mp->med_dir);
			UNLOAD(mp->med_status);
			continue;
		}
		/*
		 * Are we trying to unmount a specific
		 * host:device?
		 */
		if (device != (char *)0 &&
		    strcmp(host, mp->med_host) == 0 &&
		    strcmp(device, mp->med_device) == 0)
			break;
		/*
		 * Are we trying to unmount a specific
		 * mount point?
		 */
		if (dir != (char *)0 && strcmp(dir, mp->med_dir) == 0)
			break;
	}
	if (mp != (Media *)0) {
		doumount(mp->med_host, mp->med_device, mp->med_dir, 1);
		UNLOAD(mp->med_status);
	}
}

/*
 * Do the actual unmounting (and ejecting)
 */
/*ARGSUSED*/
static void
doumount(host, device, dir, eject)
	char	*host;
	char	*device;
	char	*dir;
	int	eject;
{
	int	fd;

	if (eject)
		msg(1,
  "Unmounting and ejecting the CD-ROM currently in drive `%s' on host `%s'.\n",
			device, host);
	else
		msg(1,
	    "Unmounting the CD-ROM currently in drive `%s' on host `%s'.\n",
			device, host);

	if (umount_fs(dir) < 0) {
		switch (errno) {
		case EBUSY:
			asktoproceed(
			    "The attempt to umount `%s' from `%s' failed.\n\
One or both of the device or mount point are still in use.\n\
See mount(1M) for further information.\n",
				device, dir);
			break;
		case EINVAL:
			asktoproceed(
			    "The attempt to umount `%s' from `%s' failed.\n\
It appears to have already been unmounted!\n",
				device, dir, device, dir);
			break;
		default:
			asktoproceed(
	    "The attempt to umount `%s' from `%s' failed:\n        %s.\n",
				device, dir, strerror(errno));
			break;
		}
	}
	if (eject) {
		/*
		 * Eject ioctl only supported on
		 * raw devices.
		 */
		device = rawname(device);

		fd = open(device, O_RDONLY);
		if (fd < 0 || ioctl(fd, CDROMEJECT) < 0) {
			asktoproceed(
	    "The attempt to eject the caddy from `%s' failed:\n        %s.\n",
				device, strerror(errno));
		}
		if (fd >= 0)
			(void) close(fd);
	}
}

static int
ispackage(dir, name)
	char	*dir;
	char	*name;
{
	char	pkginfo[MAXPATHLEN];

	(void) sprintf(pkginfo, "%s/%s/pkginfo", dir, name);
	if (access(pkginfo, R_OK) < 0)
		return (0);
	return (1);
}

static int
is4x(dir, name)
	char	*dir;
	char	*name;
{
	char	info[MAXPATHLEN];

	(void) sprintf(info, "%s/%s/_info", dir, name);
	if (access(info, R_OK) < 0)
		return (0);
	return (1);
}

static void
load_package(media, prod_dir, name)
	Media	*media;		/* media this package lives on */
	char	*prod_dir;	/* product directory */
	char	*name;		/* name of package */
{
	Modlist	*new;
	Module	*module, *avail;
	Media	*host_installed;
	Node	*tnode;

	new = new_modlist(media);
	module = new->ml_data;

	load_pkginfo(module, media->med_dir, prod_dir, name);
	load_pkgmap(module, media->med_dir, prod_dir, name);

	/*
	 * XXX Do new default processing
	 */
	module->basei = module->basedir[0] ? fsindex(module->basedir, THEO_MP) :
	    media->med_basedir && media->med_basedir[0] ?
		fsindex(media->med_basedir, THEO_MP) : fsindex("/", THEO_MP);

	if (media->med_type == INSTALLED) {
		LOAD(module->status);
		new_hash(media->med_hash, module);
		tnode = findnode(avail_mods, module->hash_name);
		if (tnode != (Node *)0) {
			avail = (Module *)tnode->data;
			LOAD(avail->status);
		} else {
			tnode = findnode(avail_mods, hashname(
			    module->short_name, module->arch, (char *)0));
			if (tnode != (Node *)0) {
				avail = (Module *)tnode->data;
				avail->status |= VLOADED;
			}
		}
	} else {
		module->type = PACKAGE;
		new_hash(avail_mods, module);
		host_installed = find_media(INSTALLED, thishost,
			(char *)0, (char *)0, (char *)0, (char *)0);
		if (host_installed) {
			if (findnode(
			    host_installed->med_hash, module->hash_name))
				LOAD(module->status);
			else if (findnode(host_installed->med_hash, hashname(
			    module->short_name, module->arch, (char *)0)))
				module->status |= VLOADED;
		}
	}
	linkmod(&media->med_contents, new);
}

static void
linkmod(list, element)
	Modlist	**list;
	Modlist	*element;
{
	Modlist	*mlp, *prev;
	char	ename[MAXPATHLEN];	/* canonicalized element name */
	char	mname[MAXPATHLEN];	/* canonicalized list member name */
	register char *src, *dest;

	/*
	 * Compare strings in a case- and
	 * space-insensitive manner.
	 */
	for (src = element->ml_data->full_name, dest = ename; *src; src++)
		if (!isspace((u_int)*src))
			*dest++ = tolower((u_int)*src);
	*dest = '\0';

	/*
	 * Link into modules list -- insertion sort
	 * alphabetically on package full name
	 */
	if (*list == (Modlist *)0 || strcmp(element->ml_data->full_name,
	    (*list)->ml_data->full_name) < 0) {
		element->ml_next = *list;
		*list = element;
	} else {
		for (prev = *list, mlp = prev->ml_next;
		    mlp; prev = mlp, mlp = mlp->ml_next) {
			for (src = mlp->ml_data->full_name, dest = mname;
			    *src; src++)
				if (!isspace((u_int)*src))
					*dest++ = tolower((u_int)*src);
			*dest = '\0';
			if (strcmp(ename, mname) < 0) {
				element->ml_next = prev->ml_next;
				prev->ml_next = element;
				return;
			}
		}
		element->ml_next = prev->ml_next;
		prev->ml_next = element;
	}
}

static void
load_cluster(module, media_dir, prod_dir)
	Module	*module;		/* this cluster */
	char	*media_dir;
	char	*prod_dir;
{
	DIR	*dirp;
	struct dirent *dp;
	char	dirname[MAXPATHLEN];
	Node	*tnode;
	Module	*target;		/* a member of this cluster */
	Modlist	*new;

	(void) sprintf(dirname, "%s/%s", media_dir, prod_dir);

	dirp = opendir(dirname);
	if (dirp == (DIR *)0)
		return;

	while (dp = readdir(dirp)) {
		if (strcmp(dp->d_name, ".") == 0 ||
		    strcmp(dp->d_name, "..") == 0)
			continue;
		/*
		 * Find the module entry corresponding
		 * to this component of the [cluster]
		 */
		tnode = findnode(avail_mods, dp->d_name);
		if (tnode) {
			target = (Module *)tnode->data;
			/*
			 * Link into this cluster's component list.
			 * Insertion sort.
			 */
			new = (Modlist *)xmalloc(sizeof (Modlist));
			new->ml_data = target;
			linkmod(&module->component, new);
			/*
			 * Link into target module's parent list.
			 * XXX Order isn't particularly important here
			 * (might be in future) so link into head.
			 */
			new = (Modlist *)xmalloc(sizeof (Modlist));
			new->ml_data = module;
			new->ml_next = target->parent;
			target->parent = new;
		}
	}
	(void) closedir(dirp);
}

static void
load_pkginfo(module, media_dir, prod_dir, name)
	Module	*module;
	char	*media_dir;
	char	*prod_dir;
	char	*name;
{
	MFILE	*mp;
	char	infoname[MAXPATHLEN];
	char	buf[BUFSIZ];
	char	*str;
	File	*file;
	int	nfiles;

	module->instdir = module->basedir;
	/*
	 * Handle architecture specific names
	 * and multiple instances by keeping
	 * track of directory name.
	 */
	module->dir_name = xstrdup(name);

	(void) sprintf(infoname, "%s/%s/%s/pkginfo", media_dir, prod_dir, name);
	mp = mopen(infoname);
	if (mp == (MFILE *)0)
		die("load_pkginfo: can't open pkginfo file `%s'\n", infoname);

	while (mgets(buf, BUFSIZ, mp)) {
		if (strncmp(buf, "PKG=", 4) == 0)
			module->short_name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "NAME=", 5) == 0)
			module->full_name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "PRODNAME=", 9) == 0)
			module->prod_name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VENDOR=", 7) == 0)
			module->vendor = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VERSION=", 8) == 0)
			module->version = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "ARCH=", 5) == 0)
			module->arch = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "DESC=", 5) == 0)
			module->desc = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "BASEDIR=", 8) == 0)
			(void) strcpy(module->basedir, get_value(buf, '='));
		else if (strncmp(buf, "CATEGORY=", 9) == 0)
			module->category = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "CLASSES=", 8) == 0)
			module->classes = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "SUNW_PKGTYPE=", 13) == 0)
			module->pkgtype = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "INSTDATE=", 9) == 0)
			module->instdate = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "HOTLINE=", 8) == 0)
			module->hotline = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "EMAIL=", 6) == 0)
			module->email = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "SUNW_ICON=", 9) == 0)
			module->icon = crackfile(buf, ICONFILE);
		else if (strncmp(buf, "SUNW_RUN=", 9) == 0) {
			file = crackfile(buf, RUNFILE);
			nfiles = 0;
			if (module->demo) {
				while (module->demo[nfiles] != (File *)0)
					nfiles++;
			}
			module->demo = xrealloc(
				module->demo, (nfiles + 2) * sizeof (File));
			module->demo[nfiles]= file;
			module->demo[nfiles + 1] = (File *)0;
		} else if (strncmp(buf, "SUNW_TEXT=", 10) == 0) {
			file = crackfile(buf, TEXTFILE);
			nfiles = 0;
			if (module->text) {
				while (module->text[nfiles] != (File *)0)
					nfiles++;
			}
			module->text = xrealloc(
				module->text, (nfiles + 2) * sizeof (File));
			module->text[nfiles]= file;
			module->text[nfiles + 1] = (File *)0;
		} else if (strncmp(buf, "CLASS=", 6) == 0) {
			str = get_value(buf, '=');
			if (!strcmp(str, "required")) {
				module->class = REQUIRED;
				/*
				 * don't like having this here...
				 * but it saves another pass
				 * over the packages
				 */
				SELECT(module->status);
			} else if (strcmp(str, "optional") == 0)
				module->class = OPTIONAL;
			else if (strcmp(str, "recommended") == 0)
				module->class = RECOMMENDED;
#ifdef notdef
		} else if (strncmp(buf, "ROOTSIZE=", 9) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_ROOT] = (int) atoi(str);
		} else if (strncmp(buf, "ETCSIZE=", 8) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_ETC] = (int) atoi(str);
		} else if (strncmp(buf, "VARSIZE=", 8) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_VAR] = (int) atoi(str);
		} else if (strncmp(buf, "OPTSIZE=", 8) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_OPT] = (int) atoi(str);
		} else if (strncmp(buf, "EXPORTSIZE=", 11) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_EXPORT] = (int) atoi(str);
		} else if (strncmp(buf, "USRSIZE=", 8) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_USR] = (int) atoi(str);
		} else if (strncmp(buf, "USROWNSIZE=", 11) == 0) {
			str = get_value(buf, '=');
			module->reqd[FS_USROWN] = (int) atoi(str);
#endif
		}
#ifdef notdef
		else
			(void) printf("unknown token `%s'", buf);
#endif
	}
	module->hash_name = xstrdup(
		hashname(module->short_name, module->arch, module->version));
	mclose(mp);
}

/*
 * load_4x() -- load a 4.x-style unbundled product
 */
static void
load_4x(media, prod_dir, name)
	Media	*media;		/* media this package lives on */
	char	*prod_dir;	/* product directory */
	char	*name;		/* name of package */
{
	MFILE	*mp;
	Modlist	*new;
	Module	*module;
	char	filename[MAXPATHLEN];
	char	buf[BUFSIZ];
	char	*os = (char *)0;
	char	*arch = (char *)0;
	File	*file;
	int	nfiles;

	new = new_modlist(media);
	module = new->ml_data;
	module->type = UNBUNDLED_4X;
	module->dir_name = xstrdup(name);

	(void) sprintf(filename, "%s/%s/%s/_info",
		media->med_dir, prod_dir, name);
	mp = mopen(filename);
	if (mp == (MFILE *)0) {
		die("load_4x: can't open _info file `%s'\n", filename);
	}

	while (mgets(buf, BUFSIZ, mp)) {
		switch (buf[0]) {
		case 'N':	/* product name */
			module->prod_name = xstrdup(get_value(buf, ':'));
			break;
		case 'V':	/* version */
			module->version = xstrdup(get_value(buf, ':'));
			break;
		case 'C':	/* vendor */
			module->vendor = xstrdup(get_value(buf, ':'));
			break;
		case 'O':	/* os release */
			os = xstrdup(get_value(buf, ':'));
			break;
		case 'A':	/* architectures */
			arch = xstrdup(get_value(buf, ':'));
			break;
		case 'Y':	/* keywords (really category) */
			module->desc = xstrdup(get_value(buf, ':'));
			break;
		case 'T':	/* text file */
			file = crackfile(buf, TEXTFILE);
			nfiles = 0;
			if (module->text) {
				while (module->text[nfiles] != (File *)0)
					nfiles++;
			}
			module->text = xrealloc(
				module->text, (nfiles + 2) * sizeof (File));
			module->text[nfiles]= file;
			module->text[nfiles + 1] = (File *)0;
			break;
		case 'I':	/* install script */
			module->install = crackfile(buf, RUNFILE);
			break;
		case 'E':	/* demo file/script script */
			file = crackfile(buf, RUNFILE);
			nfiles = 0;
			if (module->demo) {
				while (module->demo[nfiles] != (File *)0)
					nfiles++;
			}
			module->demo = xrealloc(
				module->demo, (nfiles + 2) * sizeof (File));
			module->demo[nfiles]= file;
			module->demo[nfiles + 1] = (File *)0;
			break;
		case 'B':	/* icon */
			module->icon = crackfile(buf, ICONFILE);
			break;
		default:
			break;
		}
	}
	mclose(mp);

	if (module->prod_name == (char *)0 || module->prod_name[0] == '\0')
		module->prod_name = xstrdup(module->dir_name);
	module->short_name = xstrdup(module->prod_name);
	module->full_name = xstrdup(module->prod_name);
	module->hash_name = xstrdup(
		hashname(module->short_name, module->arch, module->version));

	module->instdir = module->basedir;
	(void) strcpy(module->basedir, "/");
	module->basei = (media->med_basedir && media->med_basedir[0]) ?
		fsindex(media->med_basedir, THEO_MP) : fsindex("/", THEO_MP);

	if (arch) {
		module->arch = arch;
		if (os) {
			module->arch = (char *)xrealloc((void *)module->arch,
				strlen(module->arch) + strlen(os) + 3);
			(void) strcat(module->arch, ", ");
			(void) strcat(module->arch, os);
		}
	} else if (os)
		module->arch = os;

	new_hash(avail_mods, module);
	linkmod(&media->med_contents, new);
}

/*
 * load_installed() -- loads list of installed
 *	packages (from /var/sadm/{pkg,install}).
 */
Media *
load_installed(host)
	char	*host;
{
	Modlist	*mlp;
	Media	*new;

	/*
	 * Allocate media structure.  If we've seen this
	 * piece of media before, its contents list will
	 * be non-NULL and we don't have to do anything
	 * this time.
	 */
	new = new_media(INSTALLED, host,
	    (char *)0, sadmdir, (char *)0, (char *)0);
	if (new->med_contents != (Modlist *)0)
		return (new);
	if (new->med_hash == (List *)0)
		new->med_hash = getlist();

	if (load_dir(new, "pkg") < 0) {
		free_media(new);
		return ((Media *)0);
	}

	load_contents(new);	/* get size info */

	/*
	 * Now that we have all the modules,
	 * do the cluster-specific stuff.
	 */
	for (mlp = new->med_contents; mlp; mlp = mlp->ml_next) {
		if (mlp->ml_data->type == CLUSTER) {
			load_cluster(
			    mlp->ml_data, new->med_dir, mlp->ml_data->dir_name);
			calc_cluster_space(mlp->ml_data);
		}
	}
	link_media(new);
	return (new);
}

/*
 * Tear down the list of products installed on "host"
 */
void
clear_installed(host)
	char	*host;
{
	Node	*p;
	Media	*mp;
	Module	*mod;
	Modlist	*m1, *next1;
	Modlist	*m2, *next2;
	File	**fpp;

	mp = find_media(INSTALLED, host,
		(char *)0, (char *)0, (char *)0, (char *)0);
	if (mp == (Media *)0)
		return;

#ifdef lint
	next1 = next2 = (Modlist *)0;
#endif
	for (m1 = mp->med_contents; m1; m1 = next1) {
		next1 = m1->ml_next;
		mod = m1->ml_data;
		for (m2 = mod->parent; m2; m2 = next2) {
			next2 = m2->ml_next;
			xfree(m2);
		}
		mod->parent = (Modlist *)0;
		for (m2 = mod->component; m2; m2 = next2) {
			next2 = m2->ml_next;
			xfree(m2);
		}
		mod->component = (Modlist *)0;
		/*
		 * Because we have multiple hash entries pointing to
		 * the same Module structure, we have to free the Module
		 * ourselves.  Find all the hash entries and tell the
		 * hash list destruction routine (freenode_mem) not to
		 * free the data.
		 */
		p = findnode(mp->med_hash,
			hashname(mod->short_name, mod->arch, mod->version));
		if (p != (Node *)0)
			p->data = (void *)0;	/* don't free p->data */
		p = findnode(mp->med_hash, mod->dir_name);
		if (p != (Node *)0)
			p->data = (void *)0;	/* don't free p->data */
		p = findnode(mp->med_hash, 
			hashname(mod->short_name, mod->arch, (char *)0));
		if (p != (Node *)0)
			p->data = (void *)0;	/* don't free p->data */

		xfree((void *)mod->prod_name);
		xfree((void *)mod->full_name);
		xfree((void *)mod->short_name);
		xfree((void *)mod->hash_name);
		xfree((void *)mod->dir_name);
		xfree((void *)mod->desc);
		xfree((void *)mod->vendor);
		xfree((void *)mod->version);
		xfree((void *)mod->arch);
		xfree((void *)mod->category);
		xfree((void *)mod->classes);
		if (mod->text) {
			for (fpp = mod->text; *fpp; fpp++)
				freefile(*fpp);
			xfree(mod->text);
		}
		if (mod->demo) {
			for (fpp = mod->demo; *fpp; fpp++)
				freefile(*fpp);
			xfree(mod->demo);
		}
		freefile(mod->install);
		freefile(mod->icon);
		xfree((void *)mod->instdate);
		xfree((void *)mod->email);
		xfree((void *)mod->hotline);

		xfree(mod);	/* free the module itself (p->data) */
		xfree(m1);	/* free module list element */
	}
	mp->med_contents = (Modlist *)0;
	dellist(&mp->med_hash);
}

static void
freefile(file)
	File	*file;
{
	if (file != (File *)0) {
		xfree((void *)file->path);
		xfree((void *)file->name);
		xfree((void *)file->args);
	}
}

/*
 * Figure out how big a package is.
 */
static void
load_pkgmap(module, media_dir, prod_dir, name)
	Module	*module;
	char	*media_dir;
	char	*prod_dir;
	char	*name;
{
	MFILE	*mp;
	struct stat st;
	char	mapname[MAXPATHLEN];
	char	path[MAXPATHLEN];
	char	realpath[MAXPATHLEN];
	char	line[1024];
	char	*basedir;
	char	type;
	long	num, size;
	u_long	frsize, frshift;
	int	i, n;
	int	fsi;

	(void) sprintf(mapname, "%s/%s/%s/pkgmap", media_dir, prod_dir, name);
	mp = mopen(mapname);
	if (mp == (MFILE *)0) {
/*		die("load_pkgmap: can't open pkgmap file `%s'\n", mapname); */
		return;
	}

	/*
	 * If we can stat the pkgmap file, add its
	 * size to the running total for "/var",
	 * to account for the "contents" file.
	 */
	if (stat(mapname, &st) >= 0)
		module->reqd[ABS][FS_VAR] += st.st_size;

	if (module->instdir[0])
		basedir = module->instdir;
	else
		basedir = "/";

	while (mgets(line, sizeof (line), mp)) {
		n = sscanf(line, "%ld %c", &num, &type);
		if (n != 2)
			continue;
		if (type == 'f') {		/* regular file */
			n = sscanf(line,
			    "%*ld %*c %*s %s %*o %*s %*s %ld %*ld %*ld",
				path, &size);
			if (n != 2)
				continue;
		} else if (type == 'd') {	/* directory */
			n = sscanf(line, "%*ld %*c %*s %s", path);
			if (n != 1)
				continue;
		} else if (type == 's') {	/* symbolic link */
			n = sscanf(line, "%*ld %*c %*s %s=%*s", path);
			if (n != 1)
				continue;
		} else
			continue;
		/*
		 * Determine whether relative or absolute path;
		 * make absolute based on current basedir.
		 */
		if (strncmp(path, "$BASEDIR/", 9) == 0) {
			i = REL;
				(void) sprintf(realpath, "%s/%s",
				basedir, &path[9]);
		} else if (path[0] != '/') {
			i = REL;
			(void) sprintf(realpath, "%s/%s",
				basedir, path);
		} else {
			i = ABS;
			(void) strcpy(realpath, path);
		}
		fsi = fsindex(realpath, THEO_MP);
		fsparam(fsi, &frsize, &frshift);
		if (type == 'f') {
			size = ((size + (frsize - 1)) >> frshift) << frshift;
			module->reqd[i][fsi] += size;
		} else if (type == 'd')
			module->reqd[i][fsi] += frsize;
		else if (type == 's')
			module->reqd[i][fsi] += frsize;
	}
	mclose(mp);
	/*
	 * Make values in Kbytes
	 */
	for (n = 0; n < FS_MAX; n++) {
		module->reqd[ABS][n] /= 1024;
		module->reqd[REL][n] /= 1024;
	}
}

/*
 * Figure out how big the installed packages are.
 */
/*ARGSUSED*/
static void
load_contents(media)
	Media	*media;
{
	Node	*tnode;
	Module	*mod;
	FILE	*fp;
	char	line[MAXPATHLEN];
	char	contname[MAXPATHLEN];
	char	path[MAXPATHLEN];
	char	package[256];
	char	type;
	char	*pkgstr, *cp;
	long	size;
	u_long	frsize, frshift;
	int	n;
	int	fsi;

	(void) sprintf(contname, "%s/install/contents", sadmdir);

	fp = fopen(contname, "r");
	if (fp == (FILE *)0)
		return;

	while (fgets(line, sizeof (line), fp)) {
		n = sscanf(line, "%*s %c", &type);
		if (n != 1)
			continue;
		if (type == 'f') {		/* regular file */
			n = sscanf(line,
			    "%s %c %*s %*o %*s %*s %ld %*ld %*ld %s",
				path, &type, &size, package);
			if (n < 3)
				continue;
		} else if (type == 'd') {	/* directory */
			n = sscanf(line, "%s %c %*s %*o %*s %*s %s",
				path, &type, package);
			if (n < 3)
				continue;
		} else if (type == 's') {	/* symlink */
			n = sscanf(line, "%s=%*s %c %*s %s",
				path, &type, package);
			if (n < 3)
				continue;
		} else
			continue;

		fsi = fsindex(path, THEO_MP);
		fsparam(fsi, &frsize, &frshift);

		if (type == 'f')
			size = ((size + (frsize - 1)) >> frshift) << frshift;
		else
			size = frsize;
		size /= 1024;

		/*
		 * Don't assume only one package!
		 */
		pkgstr = strstr(line, package);
		if (pkgstr == (char *)0)
			pkgstr = package;
		cp = strchr(pkgstr, '\n');
		if (cp != (char *)0)
			*cp = '\0';
		while (*pkgstr) {
			cp = pkgstr;
			while (*cp && !isspace((u_char)*cp))
				cp++;
			(void) strncpy(package, pkgstr, cp - pkgstr);
			package[cp - pkgstr] = '\0';
			while (*cp && isspace((u_char)*cp))
				cp++;
			pkgstr = cp;
			/*
			 * package can be numbered instance,
			 * i.e., SUNWcar.1
			 */
			tnode = findnode(media->med_hash, package);
			if (tnode == (Node *)0 || tnode->data == (void *)0)
				continue;
			mod = (Module *)tnode->data;
			mod->reqd[ABS][fsi] += size;
		}
	}
	(void) fclose(fp);
}

/*
 * Read the label from a piece of media and
 * return the volume name
 */
/*ARGSUSED*/
char *
load_label(host, device)
	char	*host;
	char	*device;
{
	static struct dk_label label;
	static char namebuf[256];
	struct fs *sblock;
	char	buf[SBSIZE];
	char	*volname = (char *)0;
	int	fd;

	device = rawname(device);

	fd = open(device, O_RDONLY);
	if (fd < 0)
		return ((char *)0);

	if (read(fd, (void *)&label, sizeof (label)) != sizeof (label))
		goto done;

	if (label.dkl_magic != DKL_MAGIC) {
		/*
		 * No label, try ufs super-block
		 */
		if (lseek(fd, (off_t)SBOFF, SEEK_SET) == (off_t)SBOFF &&
		    read(fd, (void *)buf, sizeof (buf)) == sizeof (buf)) {
			/*LINTED [alignment ok]*/
			sblock = (struct fs *)buf;
			if (sblock->fs_magic == FS_MAGIC) {
				(void) sprintf(namebuf, "%lu:%lu",
				    sblock->fs_size, sblock->fs_time);
				volname = namebuf;
			}
		}
	} else
		volname = label.dkl_asciilabel;
done:
	(void) close(fd);
	return (volname);
}

/*
 * Examine table of contents and load from any
 * directories (except ".") referenced in the file.
 * We don't load from "." here -- we'll pick that
 * up in the caller (load_media).
 */
static void
load_toc(med)
	Media	*med;
{
	char	name[MAXPATHLEN];
	FILE	*fp;
	char	buf[BUFSIZ];
	Modlist	*mlp = (Modlist *)0;
	Module	*prod = (Module *)0;
	Media	*host_installed;

	(void) sprintf(name, "%s/.cdtoc", med->med_dir);
	fp = fopen(name, "r");
	if (fp == (FILE *)0)
		return;

	/*
	 * parse out Product Name, Version, and package directory
	 *
	 * PRODNAME, PRODVERS, PRODDIR
	 */
	while (fgets(buf, BUFSIZ, fp)) {
		if (buf[0] == '#')
			continue;
		else if (strncmp(buf, "PRODNAME=", 9) == 0) {
			if (prod && prod->prod_name && prod->dir_name &&
			    prod->version) {
				if (prod->short_name == (char *)0)
					prod->short_name =
						xstrdup(prod->prod_name);
				(void) sprintf(name, "%s %s",
				    prod->prod_name,
				    prod->version);
				prod->full_name = xstrdup(name);
				prod->hash_name = hashname(
				    prod->prod_name, prod->arch, prod->version);

				(void) sprintf(name, "%s/%s",
				    med->med_dir,	/* mount point */
				    prod->dir_name);	/* product dir */

				if (strcmp(prod->dir_name, ".") != 0) {
					if (load_dir(med, name) < 0)
						/* re-use mlp/prod */
						goto newprod;
				}
				new_hash(avail_mods, prod);

				host_installed = find_media(INSTALLED, thishost,
				    (char *)0, (char *)0, (char *)0, (char *)0);
				if (host_installed && findnode(
				    host_installed->med_hash, prod->hash_name))
					LOAD(prod->status);
				linkmod(&med->med_contents, mlp);
				mlp = (Modlist *)0;
			}

			if (mlp == (Modlist *)0) {
				mlp = new_modlist(med);
				prod = mlp->ml_data;
			}
newprod:
			prod->version = (char *)0;
			prod->dir_name = (char *)0;
			prod->basedir[0] = '\0';
			prod->basei = -1;
			prod->instdir = prod->basedir;
			prod->type = CLUSTER;
			prod->prod_name = xstrdup(get_value(buf, '='));
		} else if (strncmp(buf, "PRODID=", 7) == 0)
			prod->short_name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "PRODVERS=", 9) == 0)
			prod->version = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "PRODDIR=", 8) == 0)
			prod->dir_name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "PRODVENDOR=", 11) == 0)
			prod->vendor = xstrdup(get_value(buf, '='));
	}
	if (prod && prod->prod_name && prod->dir_name && prod->version) {
		if (prod->short_name == (char *)0)
			prod->short_name = xstrdup(prod->prod_name);
		(void) sprintf(name, "%s %s",
		    prod->prod_name,
		    prod->version);
		prod->full_name = xstrdup(name);
		prod->hash_name =
		    hashname(prod->prod_name, prod->arch, prod->version);

		(void) sprintf(name, "%s/%s",
		    med->med_dir,	/* mount point */
		    prod->dir_name);	/* product dir */

		if (strcmp(prod->dir_name, ".") == 0 ||
		    load_dir(med, prod->dir_name) == 0) {
			new_hash(avail_mods, prod);
			host_installed = find_media(INSTALLED, thishost,
			    (char *)0, (char *)0, (char *)0, (char *)0);
			if (host_installed && findnode(
			    host_installed->med_hash, prod->hash_name))
				LOAD(prod->status);
			linkmod(&med->med_contents, mlp);
		}
	}
	(void) fclose(fp);
}

static int
load_dir(media, dir)
	Media	*media;
	char	*dir;
{
	char	dirname[MAXPATHLEN];
	struct dirent *dp;
	DIR	*dirp;

	(void) sprintf(dirname, "%s/%s", media->med_dir, dir);

	dirp = opendir(dirname);
	if (dirp == (DIR *)0)
		return (-1);

	while ((dp = readdir(dirp)) != (struct dirent *)0) {
		if (strcmp(dp->d_name, ".") == 0 ||
		    strcmp(dp->d_name, "..") == 0)
			continue;
		(void) sprintf(dirname, "%s/%s", media->med_dir, dir);
		if (ispackage(dirname, dp->d_name))
			load_package(media, dir, dp->d_name);
		else if (is4x(dirname, dp->d_name))
			load_4x(media, dir, dp->d_name);
	}
	(void) closedir(dirp);
	return (0);
}

/*
 * Crack a file specification into component parts and
 * initialize a file structure.  The types and their
 * syntax are as follows:
 *
 * Executable types:
 *   Installation file/script:
 *	I: path_name:external_name:file_type:args
 *
 *   Demo file/script:
 *	E: path_name:external_name:file_type:args
 *	SUNW_RUN=path_name:external_name:file_type:args
 *
 * Text type:
 *	T: path_name:external_name:file_type
 *	SUNW_TEXT=path_name:external_name:file_type
 *
 * Bitmap type:
 *	B: path_name:bitmap_type
 *	SUNW_ICON=path_name:bitmap_type
 */
static File *
crackfile(buf, basetype)
	char	*buf;
	FileType basetype;
{
	File	*file;
	char	*path = "";
	char	*name = "";
	char	*type = "";
	char	*args = "";
	char	*cp;
	int	plen, nlen;

	/*
	 * For the first token, we try an '=' first
	 * assuming it's a packge -- if that doesn't
	 * work we'll fall back on _info syntax.
	 */
	path = get_value(buf, '=');
	if (path[0] == '\0') {
		path = get_value(buf, ':');
		if (path[0] == '\0')
			return ((File *)0);
	}

	file = (File *)xmalloc(sizeof (File));

	if (basetype == ICONFILE) {
		type = get_value(path, ':');
		if (type[0] != '\0') {
			cp = name;
			while (*cp != ':' && cp > path)
				--cp;
			plen = cp - path;
			if (type[0] == 'X')
				file->type = X11BITMAP;
			else
				file->type = PIXRECT;
		} else {
			plen = strlen(path);
			file->type = PIXRECT;
		}
		file->path = (char *)xmalloc(plen + 1);
		(void) strncpy(file->path, path, plen);
		file->path[plen] = '\0';
		return (file);
	}

	name = get_value(path, ':');
	if (name[0] != '\0') {
		cp = name;
		while (*cp != ':' && cp > path)
			--cp;
		/*
		 * X: path_name:external_name...
		 */
		plen = cp - path;
		type = get_value(name, ':');
		if (type[0] != '\0') {
			/*
			 * X: path_name:external_name:file_type...
			 */
			cp = type;
			while (*cp != ':' && cp > path)
				--cp;
			nlen = cp - name;
			args = get_value(type, ':');
			file->args = xstrdup(args);
		} else
			/* no file type spec */
			nlen = strlen(name);
		file->name = (char *)xmalloc(nlen + 1);
		(void) strncpy(file->name, name, nlen);
		file->name[nlen] = '\0';
	} else {
		plen = strlen(path);
		nlen = 0;
	}

	file->path = (char *)xmalloc(plen + 1);
	(void) strncpy(file->path, path, plen);
	file->path[plen] = '\0';

	switch (basetype) {
	case TEXTFILE:
		if (type[0] == 'P')
			file->type = POSTSCRIPT;
		else
			file->type = ASCII;
		break;
	case RUNFILE:
		if (type[0] == 'R')
			file->type = ROLLING;
		else
			file->type = EXECUTABLE;
		break;
	default:
		die("PANIC:  bad base file type (%d) to crackfile()!\n",
			basetype);
	}
	return (file);
}

int
runfile(file, media_dir, prod_dir, pkg_dir)
	File	*file;
	char	*media_dir;
	char	*prod_dir;
	char	*pkg_dir;
{
	char	pathname[MAXPATHLEN+1];
	char	cwd[MAXPATHLEN];
	char	demodir[MAXPATHLEN+1];
	char	*prog, *cp;
	char	cmd[BUFSIZ];
	int	len, status;

	/*
	 * Build the path to the file by concatenating
	 * all the non-null paths, including the path
	 * in the file structure itself.
	 */
	pathname[0] = '\0';
	len = 0;
	if (media_dir && MAXPATHLEN - len > 0) {
		(void) sprintf(pathname, "%.*s/", MAXPATHLEN-1, media_dir);
		len = strlen(pathname);
	}
	if (prod_dir && MAXPATHLEN - len > 0) {
		(void) sprintf(&pathname[len], "%.*s/",
			(MAXPATHLEN - 1) - len, prod_dir);
		len = strlen(pathname);
	}
	if (pkg_dir && MAXPATHLEN - len > 0) {
		(void) sprintf(&pathname[len], "%.*s/",
			(MAXPATHLEN - 1) - len, pkg_dir);
		len = strlen(pathname);
	}
	if (MAXPATHLEN - len >= 0)
		(void) sprintf(&pathname[len], "%.*s",
			MAXPATHLEN - len, file->path);
	else {
		asktoproceed(
    "The full path for %s exceeds the maximum allowable path length (%d).\n",
			file->path, MAXPATHLEN);
		return (-1);
	}
	pathname[MAXPATHLEN] = '\0';

	switch (file->type) {
	case ASCII:
		prog = getenv("PAGER");
		if (prog == (char *)0)
			prog = PAGER_DEFAULT;
		(void) sprintf(cmd, "%s %s", prog, pathname);
		tty_mode();
		status = run_cmd(cmd);
		scr_mode();
		break;
	case POSTSCRIPT:
		prog = getenv("POSTVIEW");
		if (prog == (char *)0)
			prog = PSVIEW_DEFAULT;
		(void) sprintf(cmd, "%s %s", prog, pathname);
		tty_mode();
		msg(1,
	"Loading the Postscript page viewer `%s'; this may take a moment...\n",
			prog);
		status = run_cmd(cmd);
		scr_mode();
		break;
        case EXECUTABLE:
	case ROLLING:
		if (file->type == EXECUTABLE)
			(void) sprintf(cmd, "%s %s",
				file->path, file->args ? file->args : "");
		else
			(void) sprintf(cmd, "screendemo %s", file->path);
		tty_mode();

		(void) getcwd(cwd, sizeof (cwd));
		(void) strncpy(demodir, pathname, sizeof (demodir) - 1);
		demodir[sizeof (demodir) - 1] = '\0';
		cp = strrchr(demodir, '/');
		if (cp != (char *)0)    /* cp CAN'T be null... */
			*cp = '\0';
		if (chdir(demodir) < 0)
			msg(1, "Warning:  cannot cd to %s:  %s",
				demodir, strerror(errno));
		status = run_cmd(cmd);
		if (chdir(cwd) < 0)
			msg(1, "Warning:  cannot cd back to %s:  %s",
				cwd, strerror(errno));
		scr_mode();
		break;
	default:
		asktoproceed(
		    "Sorry, I don't know what to do with the file `%s'.\n",
			file->path);
		status = -1;
		break;
	}
	return (status);
}

/*
 * Make a (theoretically) unique name from a
 * module's name, architecture, and version.
 */
char *
hashname(name, arch, version)
	char    *name;
	char    *arch;
	char    *version;
{
	static char buf[BUFSIZ];

	(void) sprintf(buf, "%s:%s:%s",
		name ? name : "none",
		arch ? arch : "all",
		version ? version : "all");
	return (buf);
}
