/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)load.c 1.5 92/08/25"

#include "ui.h"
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

#ifdef XVIEW
#include <xview/svrimage.h>
#include <xview/icon_load.h>
#endif

#define	PAGER_DEFAULT	"/bin/more"
#define	PSVIEW_DEFAULT	"pageview"

#define	INSTDIR		"/var/sadm"

static char	*sadmdir = INSTDIR;

Media	*avail_media;		/* list of media/directories we have read */
Media	*inst_media;		/* list of installed packages */

/*
 * This is a total hack...
 */
static char	*archext[] = { "", ".c", ".m", ".d", ".e", 0 };

static Media *current_media;		/* currently loaded media */
static Category *current_category;	/* currently active category */

/*
 * local definitions
 */
#ifdef __STDC__
static Media	*new_media(MediaType, char *, char *, char *, char *);
static void	free_media(Media *);
static void	link_media(Media *);
static Modlist	*new_modlist(Media *);
static void	new_hash(Media *, Module *);
static Category *add_category(Category *, char *);
static void	doumount(char *, char *, char *, int);
static void	doeject(char *, char *);
static int	ispackage(char *, char *);
static int	is4x(char *, char *);
static void	load_package(Media *, Module *, char *, char *);
static void	link_member(Module *, char *);
static void	link_module(Modlist **, Modlist *);
static void	load_clustertoc(Media *, Module *, char *);
static void	load_pkginfo(Module *, char *, char *, char *);
static void	freefile(File *);
static void	load_pkgmap(Module *, char *, char *, char *);
static void	load_4x(Media *, char *, char *);
static int	load_toc(Media *);
static int	load_dir(Media *, Module *, char *);
static File	*crackfile(char *, char *, FileType);
/*
 * Broken header file
 */
extern int	strcasecmp(const char *, const char *);
#else
static Media	*new_media();
static void	free_media();
static void	link_media();
static Modlist	*new_modlist();
static void	new_hash();
static Category *add_category();
static void	doumount();
static void	doeject();
static int	ispackage();
static int	is4x();
static void	load_package();
static void	link_member();
static void	link_module();
static void	load_clustertoc();
static void	load_pkginfo();
static void	freefile();
static void	load_pkgmap();
static void	load_4x();
static int	load_toc();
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
	Media	*media;

	begin_wait(Basescreen,
	    xstrdup(gettext("Determining what is installed on your system")),
	    xstrdup(gettext("0 modules")));

	(void) init_fs_list();

	(void) load_installed(thishost);
	end_wait();

	/*
	 * If user specified an initial directory,
	 * try to load from it.  If unsuccessful,
	 * reset initial directory to null.
	 */
	if (device_name != (char *)0) {
		media = LoadMedia(MOUNTED_FS,
		    (char *)0, (char *)0, device_name);
		if (media == (Media *)0)
			device_name = (char *)0;
	} else if (show_notice)
		ask_for_mode();
}

/*
 * new_media() -- Called when a new piece of media is
 *	loaded.  Returns pointer to new media or existing
 *	entry if already on the media list.
 */
static Media *
new_media(type, host, device, dir, volume)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
{
	Media	*mp;
	char	dirbuf[MAXPATHLEN];

	mp = find_media(type, host, device, dir, volume);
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
				die(gettext(
			    "PANIC:  cannot get current working directory!\n"));
			(void) strcat(dirbuf, "/");
			(void) strcat(dirbuf, dir);
			mp->med_dir = xstrdup(dirbuf);
		} else
			mp->med_dir = xstrdup(dir);
		mp->med_volume = xstrdup(volume);
		mp->med_nmods = 0;
		mp->med_contents = (Modlist *)0;
		mp->med_categories.cat_name = xstrdup(gettext("All Software"));
		mp->med_categories.cat_contents = (Modlist *)0;
		mp->med_categories.cat_media = mp;
		mp->med_categories.cat_next = (Category *)0;
		mp->med_next = (Media *)0;
		mp->med_hash = getlist();
	}
	return (mp);
}

static void
free_media(media)
	Media	*media;
{
	dellist(&media->med_hash);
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
find_media(type, host, device, dir, volume)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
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
new_hash(media, mod)
	Media	*media;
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
	(void) addnode(media->med_hash, tnode);

	tnode = getnode();
	tnode->key = xstrdup(mod->dir_name);
	tnode->data = (void *)mod;
	(void) addnode(media->med_hash, tnode);

	/*
	 * Alias for wild-carded version, so we can match
	 * available software and installed software for
	 * load status regardless of versions.
	 */
	key = hashname(mod->short_name, mod->arch, (char *)0);
	if (findnode(media->med_hash, key) == (Node *)0) {
		tnode = getnode();
		tnode->key = xstrdup(key);
		tnode->data = (void *)mod;
		(void) addnode(media->med_hash, tnode);
	}
}

static Category *
add_category(list, name)
	Category	*list;
	char		*name;
{
	Category	*new, *prev, *catp;

	new = (Category *)xmalloc(sizeof (Category));
	new->cat_name = xstrdup(name);
	new->cat_contents = (Modlist *)0;
	new->cat_media = list->cat_media;
	new->cat_next = (Category *)0;

	/*
	 * Link into category list -- insertion sort
	 * alphabetically on category name.  The first
	 * category is ALWAYS the "All Software" one.
	 */
	for (prev = list, catp = list->cat_next;
	    catp; prev = catp, catp = catp->cat_next) {
		if (strcasecmp(name, catp->cat_name) < 0)
			break;
	}
	new->cat_next = prev->cat_next;
	prev->cat_next = new;

	return (new);
}

void
add_to_category(mod, names)
	Module	*mod;
	char	*names;
{
	Category *list = &mod->media->med_categories;
	Category *catp;
	Modlist	*mlp;
	char    namebuf[MAXCATNAMELEN];
	char *cp, *end;
 
	cp = names;
	while (*cp != '\0') {
		while (*cp && (isspace((u_char)*cp) || *cp == ','))
			cp++;
		if (*cp == '\0')
			break;
		end = cp;
		while (*end && *end != ',')
			end++;
		(void) strncpy(namebuf, cp, end - cp);
		namebuf[end - cp] = '\0';
		cp = end;
		/*
		 * Loop through category list, looking
		 * for matching category entries.  If
		 * found, add module to category.  If
		 * not found, add as a new category.
		 * We skip the first category -- it's the
		 * entire contents list.
		 */
		for (catp = list->cat_next; catp; catp = catp->cat_next) {
			if (strcmp(namebuf, catp->cat_name) == 0)
				/* found match */
				break;
		}
		if (catp == (Category *)0)
			catp = add_category(list, namebuf);

		mlp = (Modlist *)xmalloc(sizeof (Modlist));
		mlp->ml_data = mod;

		link_module(&catp->cat_contents, mlp);
	}
}

void
set_category(category)
	Category	*category;
{
	current_category = category;
}

Category *
#ifdef __STDC__
get_category(void)
#else
get_category()
#endif
{
	return (current_category);
}

void
set_media(media)
	Media	*media;
{
	current_media = media;
	InitCategory();
}

Media *
#ifdef __STDC__
get_media(void)
#else
get_media()
#endif
{
	return (current_media);
}

/*
 * Returns media descriptor of mounted CD
 */
/*ARGSUSED*/
Media *
mount_media(type, host, device, dir, volume, contents)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	char	*contents;	/* something to use in a user propmt, */
				/* if the disk doesn't have a true label */
{
	char	*loaded;
	Media	*md = (Media *)0;

	if (volume != (char *)0) {
		/*
		 * We care about what's in the drive, i.e.,
		 * we're asking for a specific piece of media.
		 */
		do {
			loaded = load_label(host, device);
			if (loaded != (char *)0) {
				/*
				 * There is something in the drive
				 */
				if (strcmp(loaded, volume)) {
					/*
					 * but it's not the volume we want
					 */
					unload_media(type,
					    host, device, dir, loaded, 1);
					loaded = (char *)0;
				}
			}
			/*
			 * Either there was nothing in the drive or
			 * we just ejected the "bad" volume.  Ask
			 * the user to put in the volume we want.
			 * Let them abort if they want.
			 */
			if (loaded == (char *)0 &&
			    ask_for_mount(host, device, volume, contents) == 0)
				break;
		} while (loaded == (char *)0);
	} else {
		/*
		 * We don't care what the user puts
		 * in the drive -- we'll just go ahead
		 * and use whatever's there.
		 */
		loaded = load_label(host, device);
		if (loaded != (char *)0) {
			/*
			 * Something's in the drive, see if
			 * the user want us to use it or
			 * eject it and use another volume.
			 */
			if (confirm(Loadscreen,
			    xstrdup(gettext("Load")),
			    xstrdup(gettext("Eject")),
			    xstrdup(gettext("Do you want to load the volume\n\
currently in drive `%s'\nor eject it and insert another?")),
			    device) == 0) {
				unload_media(type,
					host, device, dir, (char *)0, 1);
				loaded = (char *)0;
			}
		}
		/*
		 * Ask for a volume if one's
		 * not already in the drive.
		 */
		while (loaded == (char *)0 &&
		    ask_for_mount(host, device, volume, contents))
			loaded = load_label(host, device);
	}

	if (loaded != (char *)0)
		md = load_media(type, host, device, dir, loaded);

	return (md);
}

Media *
load_media(type, host, device, dir, volume)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
{
	char	buf[2000];
	Media	*media;
	Modlist	*mlp, *new;
	int	status;

	media = find_media(type, host, device, dir, volume);

	if (type == CDROM &&
	    (media == (Media *)0 || !ISMOUNTED(media->med_status))) {
		status = mount_fs(device, dir, "hsfs");
		if (status < 0 && errno == EINVAL)
			status = mount_fs(device, dir, "ufs");
		if (status < 0) {
			switch (errno) {
			case EBUSY:
				asktoproceed(Loadscreen, gettext(
			"Your attempt to mount `%s' on `%s' has failed.\n\
One or both of the device or mount point are already in use.\n\
See mount(1M) for further information.\n"),
				    device, dir);
				break;
			case ENXIO:
				asktoproceed(Loadscreen, gettext(
			"Your attempt to mount `%s' on `%s' has failed.\n\
There does not appear to be a disk caddy inserted in the drive.\n"),
				    device, dir);
				break;
			case EINVAL:
				asktoproceed(Loadscreen, gettext(
			"Your attempt to mount `%s' on `%s' has failed.\n\
Disk partition `%s' is not formatted with a ufs or hsfs file system.\n"),
				    device, dir, device);
				break;
			default:
				asktoproceed(Loadscreen, gettext(
	"Your attempt to mount `%s' on `%s' has failed:\n        %s.\n"),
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
	media = new_media(type, host, device, dir, volume);
	MOUNT(media->med_status);
	LOAD(media->med_status);
	if (media->med_contents != (Modlist *)0) {
		set_media(media);
		return (media);
	}

	if (type == MOUNTED_FS)
		(void) sprintf(buf, gettext("Scanning `%s'"), dir);
	else
		(void) sprintf(buf, gettext("Scanning `%s'"), device);

	dir = media->med_dir;	/* may have converted relative to absolute */

	begin_wait(Loadscreen, xstrdup(buf), xstrdup(gettext("0 modules")));

	if (load_toc(media) < 0) {
		end_wait();
		if (media->med_type == CDROM) {
			asktoproceed(Loadscreen, gettext(
			    "The CD-ROM `%s' mounted on `%s'\n\
does not appear to contain a file system!\n"),
				device, dir);
			unload_media(CDROM, host, device, dir, (char *)0, 1);
		} else {
			asktoproceed(Loadscreen, gettext(
			    "Cannot open directory `%s':  %s\n"),
				dir, strerror(errno));
		}
		free_media(media);
		return ((Media *)0);
	}

	end_wait();

	if (media->med_contents == (Modlist *)0) {
		if (media->med_type == CDROM && device != (char *)0)
			/*
			 * We'll leave it mounted anyway, and allow the
			 * user to use the change directory command to
			 * manually locate software on the CD.
			 */
			asktoproceed(Loadscreen, gettext(
		    "Note:  The CD-ROM `%s' mounted on `%s'\n\
does not contain any installable software.\n"),
				device, dir);
		else {
			asktoproceed(Loadscreen, gettext(
		    "Note:  The directory `%s' does not contain\n\
any installable software.\n"),
				dir);
			free_media(media);
			return ((Media *)0);
		}
	}

	/*
	 * Now that we have all the modules, do
	 * the product- and cluster-specific stuff.
	 */
	for (mlp = media->med_contents; mlp; mlp = mlp->ml_next) {
		Module	*mod = mlp->ml_data;
		/*
		 * Look for modules with uninitialized parent
		 * lists associated with products (these will
		 * be metaclusters).  Link them into their
		 * parent product's contents list and link the
		 * product into their parent list.
		 */
		if (mod->product && mod->parent == (Modlist *)0) {
			/*
			 * Link module into the products's
			 * component list (insertion sort).
			 */
			new = (Modlist *)xmalloc(sizeof (Modlist));
			new->ml_data = mod;
			link_module(&mod->product->component, new);
			/*
			 * Link the product into the module's parent list.
			 * XXX Order isn't particularly important here
			 * (might be in future) so link into head.
			 */
			new = (Modlist *)xmalloc(sizeof (Modlist));
			new->ml_data = mod->product;
			new->ml_next = mod->parent;
			mod->parent = new;
		}
		if (mod->type == CLUSTER)
			calc_cluster_space(mod, mod);
	}

	/*
	 * There's always 1 category -- the one
	 * containing all the softwre on the media.
	 * Initialize its contents pointer.
	 */
	media->med_categories.cat_contents = media->med_contents;

	link_media(media);
	set_media(media);
	return (media);
}

/*
 * Unload/unmount media from host/device or from dir
 */
/*ARGSUSED*/
void
unload_media(type, host, device, dir, volume, eject)
	MediaType type;
	char	*host;
	char	*device;
	char	*dir;
	char	*volume;
	int	eject;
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
				eject);
			(void) rm_directory(mp->med_dir);
			UNMOUNT(mp->med_status);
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
		doumount(mp->med_host, mp->med_device, mp->med_dir, eject);
		UNMOUNT(mp->med_status);
		UNLOAD(mp->med_status);
	} else if (eject)
		doeject(host, device);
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
	msg(Loadscreen, 1, gettext("Unmounting CDROM device `%s'\n"), device);

	if (umount_fs(dir) < 0) {
		switch (errno) {
		case EBUSY:
			asktoproceed(Loadscreen, gettext(
			    "The attempt to umount `%s' from `%s' failed.\n\
One or both of the device or mount point are still in use.\n\
See mount(1M) for further information.\n"),
				device, dir);
			break;
		case EINVAL:
			asktoproceed(Loadscreen, gettext(
			    "The attempt to umount `%s' from `%s' failed.\n\
It appears to have already been unmounted!\n"),
				device, dir);
			break;
		default:
			asktoproceed(Loadscreen, gettext(
	    "The attempt to umount `%s' from `%s' failed:\n        %s.\n"),
				device, dir, strerror(errno));
			break;
		}
	}

	msg(Loadscreen, 1, "");

	if (eject)
		doeject(host, device);

}

/*ARGSUSED*/
static void
doeject(host, device)
	char	*host;
	char	*device;
{
	int	fd;

	msg(Loadscreen, 1,
	    gettext("Ejecting CDROM device `%s'.\n"), device);
	/*
	 * Eject ioctl only supported on
	 * raw devices.
	 */
	device = rawname(device);

	fd = open(device, O_RDONLY);
	if (fd < 0 || ioctl(fd, CDROMEJECT) < 0) {
		asktoproceed(Loadscreen, gettext(
    "The attempt to eject the caddy from\n`%s' failed:  %s.\n"),
			device, strerror(errno));
	}

	if (fd >= 0)
		(void) close(fd);

	msg(Loadscreen, 1, "");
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
load_package(media, product, prod_dir, pkg_dir)
	Media	*media;		/* media this package lives on */
	Module	*product;	/* parent product (can be null) */
	char	*prod_dir;	/* product directory */
	char	*pkg_dir;	/* package directory */
{
	Modlist	*new;
	Module	*module, *avail;
	Media	*host_installed, *mp;
	Node	*tnode;

	new = new_modlist(media);
	module = new->ml_data;

	module->product = product;

	load_pkginfo(module, media->med_dir, prod_dir, pkg_dir);
	load_pkgmap(module, media->med_dir, prod_dir, pkg_dir);
	load_depend(module, media->med_dir, prod_dir, pkg_dir);

	/*
	 * XXX Do new default processing
	 */
	module->basei = module->basedir[0] ?
	    fsindex(module->basedir, THEO_MP) : fsindex("/", THEO_MP);

	if (media->med_type == INSTALLED) {
		LOAD(module->status);
		new_hash(media, module);
		for (mp = avail_media; mp != (Media *)0; mp = mp->med_next) {
			if (mp->med_type == INSTALLED)
				continue;
			tnode = findnode(mp->med_hash, module->hash_name);
			if (tnode != (Node *)0) {
				avail = (Module *)tnode->data;
				LOAD(avail->status);
			} else {
				tnode = findnode(mp->med_hash, hashname(
				    module->short_name,
				    module->arch,
				    (char *)0));
				if (tnode != (Node *)0) {
					avail = (Module *)tnode->data;
					avail->status |= (LOADED|VLOADED);
				}
			}
		}
	} else {
		module->type = PACKAGE;
		new_hash(media, module);
		host_installed = find_media(INSTALLED, thishost,
			(char *)0, (char *)0, (char *)0);
		if (host_installed) {
			if (findnode(
			    host_installed->med_hash, module->hash_name))
				LOAD(module->status);
			else if (findnode(host_installed->med_hash, hashname(
			    module->short_name, module->arch, (char *)0)))
				module->status |= (LOADED|VLOADED);
		}
	}
	incr_wait();
	media->med_nmods++;
	link_module(&media->med_contents, new);
}

static void
link_member(cluster, member_base)
	Module	*cluster;	/* the cluster itself */
	char	*member_base;	/* the [base] name of the cluster member */
{
	Modlist	*new;
	Module	*target;
	Node	*tnode;
	char	member_name[256];
	char	**cpp;

	/*
	 * Find the module entry corresponding
	 * to this component of the [cluster].
	 */
	for (cpp = archext; *cpp; cpp++) {
		(void) sprintf(member_name, "%s%s", member_base, *cpp);
		/*
		 * Match dir_name entry
		 */
		tnode = findnode(cluster->media->med_hash, member_name);
		if (tnode) {
			target = (Module *)tnode->data;
			/*
			 * Link into this cluster's component list.
			 * Insertion sort.
			 */
			new = (Modlist *)xmalloc(sizeof (Modlist));
			new->ml_data = target;
			link_module(&cluster->component, new);
			/*
			 * Link into target module's parent list.
			 * XXX Order isn't particularly important here
			 * (might be in future) so link into head.
			 */
			new = (Modlist *)xmalloc(sizeof (Modlist));
			new->ml_data = cluster;
			new->ml_next = target->parent;
			target->parent = new;
		}
	}
}

static void
load_clustertoc(media, product, prod_dir)
	Media	*media;
	Module	*product;
	char	*prod_dir;
{
	MFILE	*mp;
	char	tocname[MAXPATHLEN];
	char	buf[BUFSIZ];
	Modlist	*new;
	Module	*module;

	(void) sprintf(tocname, "%s/%s/.clustertoc", media->med_dir, prod_dir);

	mp = mopen(tocname);
	if (mp == (MFILE *)0)
		return;

	while (mgets(buf, BUFSIZ, mp)) {
		buf[strlen(buf) - 1] = '\0';
		if (buf[0] == '#' || buf[0] == '\n')
			continue;
		if (strncmp(buf, "CLUSTER=", 8) == 0 ||
		    strncmp(buf, "METACLUSTER=", 12) == 0) {
			new = new_modlist(media);
			module = new->ml_data;
			module->instdir = module->basedir;
			module->short_name = xstrdup(get_value(buf, '='));
			module->dir_name = xstrdup(module->short_name);
			module->product = product;
			module->arch = (char *)0;
			module->type = CLUSTER;
		} else if (strncmp(buf, "NAME=", 5) == 0)
			module->full_name = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "DESC=", 5) == 0)
			module->desc = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VENDOR=", 7) == 0)
			module->vendor = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "VERSION=", 8) == 0)
			module->version = xstrdup(get_value(buf, '='));
		else if (strncmp(buf, "SUNW_CSRMEMBER=", 15) == 0)
			link_member(module, get_value(buf, '='));
		else if (strncmp(buf, "END", 3) == 0) {
			module->hash_name = xstrdup(
				hashname(module->short_name,
				    module->arch, module->version));
			if (module->category != (char *)0)
				add_to_category(module, module->category);
			new_hash(media, module);
			incr_wait();
			media->med_nmods++;
			link_module(&media->med_contents, new);
		}
	}
	mclose(mp);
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
	char	dirname[MAXPATHLEN];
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

	(void) sprintf(dirname, "%s/%s/%s", media_dir, prod_dir, name);
	(void) sprintf(infoname, "%s/pkginfo", dirname);

	mp = mopen(infoname);
	if (mp == (MFILE *)0)
		die(gettext(
		    "load_pkginfo: can't open pkginfo file `%s'\n"), infoname);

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
			module->icon = crackfile(dirname, buf, ICONFILE);
		else if (strncmp(buf, "SUNW_RUN=", 9) == 0) {
			file = crackfile(dirname, buf, RUNFILE);
			nfiles = 0;
			if (module->demo) {
				while (module->demo[nfiles] != (File *)0)
					nfiles++;
			}
			module->demo = xrealloc(
				module->demo, (nfiles + 2) * sizeof (File));
			module->demo[nfiles] = file;
			module->demo[nfiles + 1] = (File *)0;
		} else if (strncmp(buf, "SUNW_TEXT=", 10) == 0) {
			file = crackfile(dirname, buf, TEXTFILE);
			nfiles = 0;
			if (module->text) {
				while (module->text[nfiles] != (File *)0)
					nfiles++;
			}
			module->text = xrealloc(
				module->text, (nfiles + 2) * sizeof (File));
			module->text[nfiles] = file;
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
	}
	module->hash_name = xstrdup(
		hashname(module->short_name, module->arch, module->version));
	if (module->category != (char *)0)
		add_to_category(module, module->category);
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
	char	dirname[MAXPATHLEN];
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

	(void) sprintf(dirname, "%s/%s/%s", media->med_dir, prod_dir, name);
	(void) sprintf(filename, "%s/_info", dirname);
	mp = mopen(filename);
	if (mp == (MFILE *)0) {
		die(gettext("load_4x: can't open _info file `%s'\n"), filename);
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
			module->category = xstrdup(get_value(buf, ':'));
			break;
		case 'T':	/* text file */
			file = crackfile(dirname, buf, TEXTFILE);
			nfiles = 0;
			if (module->text) {
				while (module->text[nfiles] != (File *)0)
					nfiles++;
			}
			module->text = xrealloc(
				module->text, (nfiles + 2) * sizeof (File));
			module->text[nfiles] = file;
			module->text[nfiles + 1] = (File *)0;
			break;
		case 'I':	/* install script */
			module->install = crackfile(dirname, buf, RUNFILE);
			break;
		case 'E':	/* demo file/script script */
			file = crackfile(dirname, buf, RUNFILE);
			nfiles = 0;
			if (module->demo) {
				while (module->demo[nfiles] != (File *)0)
					nfiles++;
			}
			module->demo = xrealloc(
				module->demo, (nfiles + 2) * sizeof (File));
			module->demo[nfiles] = file;
			module->demo[nfiles + 1] = (File *)0;
			break;
		case 'B':	/* icon */
			module->icon = crackfile(dirname, buf, ICONFILE);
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
	module->basei = fsindex("/", THEO_MP);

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

	if (module->category != (char *)0)
		add_to_category(module, module->category);

	new_hash(media, module);
	incr_wait();
	media->med_nmods++;
	link_module(&media->med_contents, new);
}

static void
link_module(list, element)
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
			if (strcmp(ename, mname) < 0)
				break;
		}
		element->ml_next = prev->ml_next;
		prev->ml_next = element;
	}
}

/*
 * load_installed() -- loads list of installed
 *	packages (from /var/sadm/{pkg,install}).
 */
Media *
load_installed(host)
	char	*host;
{
	Media	*new;

	/*
	 * Allocate media structure.  If we've seen this
	 * piece of media before, its contents list will
	 * be non-NULL and we don't have to do anything
	 * this time.
	 */
	new = new_media(INSTALLED, host, (char *)0, sadmdir, (char *)0);
	if (new->med_contents != (Modlist *)0)
		return (new);
	if (new->med_hash == (List *)0)
		new->med_hash = getlist();

	if (load_dir(new, (Module *)0, "pkg") < 0) {
		free_media(new);
		return ((Media *)0);
	}

	new->med_categories.cat_contents = new->med_contents;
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
	Category *cat, *nextcat;
	File	**fpp;

	mp = find_media(INSTALLED, host, (char *)0, (char *)0, (char *)0);
	if (mp == (Media *)0)
		return;

#ifdef lint
	next1 = next2 = (Modlist *)0;
	nextcat = (Category *)0;
#endif
	/*
	 * Free the category structures
	 * starting with the *second*.
	 * The first is statically allocated.
	 */
	for (cat = mp->med_categories.cat_next; cat; cat = nextcat) {
		nextcat = cat->cat_next;
		for (m1 = cat->cat_contents; m1; m1 = next1) {
			next1 = m1->ml_next;
			xfree(m1);
		}
		xfree(cat->cat_name);
		xfree(cat);
	}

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
	mp->med_nmods = 0;
	mp->med_contents = (Modlist *)0;
	mp->med_categories.cat_contents = (Modlist *)0;
	mp->med_categories.cat_next = (Category *)0;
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
	if (mp == (MFILE *)0)
		return;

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
 * Examine table of contents, create products
 * and load from any directories referenced in
 * the file.  If no .cdtoc, just examine the
 * directories in "." and fudge a product.
 */
static int
load_toc(med)
	Media	*med;
{
	char	name[MAXPATHLEN];
	FILE	*fp;
	char	buf[BUFSIZ];
	Modlist	*mlp = (Modlist *)0;
	Module	*prod = (Module *)0;
	Media	*host_installed;
	int	status = -1;

	(void) sprintf(name, "%s/.cdtoc", med->med_dir);
	fp = fopen(name, "r");
	if (fp == (FILE *)0)
		return (load_dir(med, (Module *)0, "."));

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

				if (load_dir(med, prod, prod->dir_name) < 0) {
					/* re-use mlp/prod */
					xfree(prod->full_name);
					xfree(prod->short_name);
					xfree(prod->vendor);
					xfree(prod->version);
					xfree(prod->dir_name);
					(void) memset((char *)prod, 0,
						sizeof (Module));
					goto newprod;
				} else
					status = 0;

				new_hash(med, prod);

				host_installed = find_media(INSTALLED, thishost,
				    (char *)0, (char *)0, (char *)0);
				if (host_installed && findnode(
				    host_installed->med_hash, prod->hash_name))
					LOAD(prod->status);
				incr_wait();
				med->med_nmods++;
				link_module(&med->med_contents, mlp);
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
			prod->product = (Module *)0;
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
		(void) sprintf(name, "%s %s", prod->prod_name, prod->version);
		prod->full_name = xstrdup(name);
		prod->hash_name =
		    hashname(prod->prod_name, prod->arch, prod->version);

		if (load_dir(med, prod, prod->dir_name) == 0) {
			new_hash(med, prod);
			host_installed = find_media(INSTALLED, thishost,
			    (char *)0, (char *)0, (char *)0);
			if (host_installed && findnode(
			    host_installed->med_hash, prod->hash_name))
				LOAD(prod->status);
			incr_wait();
			med->med_nmods++;
			link_module(&med->med_contents, mlp);
			status = 0;
		}
	}
	(void) fclose(fp);
	return (status);
}

/*
 * Load the module and module descriptions from the
 * given directory.  We do packages and 4.x unbundleds
 * first, then clusters, and finally, "metaclusters."
 * The latter two are read from the .clustertoc file.
 */
static int
load_dir(media, product, prod_dir)
	Media	*media;
	Module	*product;	/* product we're loading (can be null) */
	char	*prod_dir;	/* product directory */
{
	char	dirname[MAXPATHLEN];
	struct dirent *dp;
	DIR	*dirp;

	(void) sprintf(dirname, "%s/%s", media->med_dir, prod_dir);

	dirp = opendir(dirname);
	if (dirp == (DIR *)0)
		return (-1);

	while ((dp = readdir(dirp)) != (struct dirent *)0) {
		if (strcmp(dp->d_name, ".") == 0 ||
		    strcmp(dp->d_name, "..") == 0)
			continue;
		(void) sprintf(dirname, "%s/%s", media->med_dir, prod_dir);
		if (ispackage(dirname, dp->d_name))
			load_package(media, product, prod_dir, dp->d_name);
		else if (is4x(dirname, dp->d_name))
			load_4x(media, prod_dir, dp->d_name);
	}
	(void) closedir(dirp);

	load_clustertoc(media, product, prod_dir);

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
crackfile(dir, buf, basetype)
	char	*dir;
	char	*buf;
	FileType basetype;
{
	File	*file;
	char	*path = "";
	char	*name = "";
	char	*type = "";
	char	*args = "";
	char	*cp;
	int	plen, nlen, dlen;

	dlen = strlen(dir) + 1;	/* <dir>/ */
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
		if (path[0] == '/') {
			/*
			 * Someone was stupid enough to use
			 * an absolute path...
			 */
			file->path = (char *)xmalloc(plen + 1);
			(void) strncpy(file->path, path, plen);
			file->path[plen] = '\0';
		} else {
			file->path = (char *)xmalloc(dlen + plen + 1);
			(void) sprintf(file->path, "%s/", dir);
			(void) strncat(file->path, path, plen);
			file->path[dlen + plen] = '\0';
		}
#ifdef XVIEW
		if (file->type == X11BITMAP) {
			extern Server_image icon_load_x11bm(char *, char *);

			file->data = (void *)icon_load_x11bm(file->path,
				gettext("Bad icon file"));
		} else if (file->type == PIXRECT) {
			file->data = (void *)icon_load_svrim(file->path,
				gettext("Bad icon file"));
		} else
			file->data = (void *)0;
#endif
		return (file);
	}

	file->data = (caddr_t)0;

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

	if (path[0] == '/') {
		/*
		 * Someone was stupid enough to use
		 * an absolute path...
		 */
		file->path = (char *)xmalloc(plen + 1);
		(void) strncpy(file->path, path, plen);
		file->path[plen] = '\0';
	} else {
		file->path = (char *)xmalloc(dlen + plen + 1);
		(void) sprintf(file->path, "%s/", dir);
		(void) strncat(file->path, path, plen);
		file->path[dlen + plen] = '\0';
	}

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
		die(gettext(
		    "PANIC:  bad base file type (%d) to crackfile()!\n"),
			basetype);
	}
	return (file);
}

int
runfile(file)
	File	*file;
{
	char	*prog, *cp;
	char	cwd[MAXPATHLEN];
	char	demodir[MAXPATHLEN+1];
	char	cmd[BUFSIZ];
	int	status;

	if (tty_busy() < 0)
		return (-1);

	switch (file->type) {
	case ASCII:
		prog = getenv("PAGER");
		if (prog == (char *)0)
			prog = PAGER_DEFAULT;
		(void) sprintf(cmd, "%s %s", prog, file->path);
		status = run_cmd(cmd, 0, 1);
		break;
	case POSTSCRIPT:
		prog = getenv("POSTVIEW");
		if (prog == (char *)0)
			prog = PSVIEW_DEFAULT;
		(void) sprintf(cmd, "%s %s", prog, file->path);
		msg(Basescreen, 1, gettext(
	"Loading the Postscript page viewer `%s'; this may take a moment...\n"),
			prog);
		status = run_cmd(cmd, 0, 1);
		msg(Basescreen, 1, "");
		break;
	case EXECUTABLE:
	case ROLLING:
		if (file->type == EXECUTABLE)
			(void) sprintf(cmd, "%s %s",
				file->path, file->args ? file->args : "");
		else
			(void) sprintf(cmd, "screendemo %s", file->path);
		(void) getcwd(cwd, sizeof (cwd));
		(void) strncpy(demodir, file->path, sizeof (demodir) - 1);
		demodir[sizeof (demodir) - 1] = '\0';
		cp = strrchr(demodir, '/');
		if (cp != (char *)0)	/* cp CAN'T be null... */
			*cp = '\0';
		if (chdir(demodir) < 0)
			msg(Termscreen, 1,
			    gettext("Warning:  cannot cd to %s:  %s"),
				demodir, strerror(errno));
		status = run_cmd(cmd, 0, 1);
		if (chdir(cwd) < 0)
			msg(Termscreen, 1,
			    gettext("Warning:  cannot cd back to %s:  %s"),
				cwd, strerror(errno));
		break;
	default:
		asktoproceed(Loadscreen, gettext(
		    "Sorry, I don't know what to do with the file `%s'.\n"),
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
