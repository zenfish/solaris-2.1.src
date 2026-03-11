
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)copy_files.c	1.2	92/07/16 SMI"

/*
 * copy_files
 *
 * This routine copies the contents of one directory into another.
 */

#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/fcntl.h>

extern char *error;

copy(char *source, char *target, int uid, int gid)
{
	register int fi, fo, n;
	register mode_t savemode;
	struct stat stbuf;
	char buf[8192];

	fi = open(source, O_RDONLY);
	if (fi < 0) {
		sprintf(error,"Could not open %s: %s",source,strerror(errno));
		return (1);
	}

	fo = open(target, O_WRONLY | O_CREAT | O_EXCL, 0);
	if (fo < 0) {
		sprintf(error,"Could not open %s: %s",target,strerror(errno));
		return (1);
	}

	if(stat(source,&stbuf) < 0) {
		sprintf(error,"Could not stat %s: %s",source,strerror(errno));
		return(1);
	}
	savemode = stbuf.st_mode;

	for (;;) {
		n = read(fi, buf, sizeof(buf));
		if (n == 0) {
			break;
		} else if (n < 0) {
			close(fi);
			close(fo);
			unlink(target);
			sprintf(error,"Error reading %s: %s",source,
			    strerror(errno));
			return (1);
		} else if (write(fo, buf, n) != n) {
			close(fi);
			close(fo);
			unlink(target);
			sprintf(error,"Error writing %s: %s",target,
			    strerror(errno));
			return (1);
		}
	}

	/* Now set the correct permissions on this file */
	if (chmod( target, savemode) != 0) {
		sprintf(error,"Could not change access permissions on %s: %s",
			target, strerror(errno));
                return(1);
        }

	/* And set the correct ownership */
	if (chown( target, uid, gid) != 0) {
		sprintf(error,"Could not change ownership of %s: %s",
			target, strerror(errno));
		return(1);
	}

	close(fi);
	if (close(fo) < 0) {
		sprintf(error,"Could not write out %s: %s",
			target, strerror(errno));
		return (1);
	}
	return (0);
}



int
copy_files(char *dir_target, char *dir_source, int uid, int gid)
{
	char source[MAXPATHLEN], target[MAXPATHLEN];
	struct dirent *dp;
	DIR *dirp;

	/* Read the contents of the source directory */
	if ((dirp = opendir(dir_source)) == NULL) {
		sprintf(error, "Can't open directory %s: %d",dir_source, errno);
		return(1);;
	}
	while ((dp = readdir(dirp)) != NULL) {
		if (!strcmp(".", dp->d_name) ||
		    !strcmp("..", dp->d_name))
			continue;

		/* Build the name of the source and destinations */
		sprintf(source,"%s/%s",dir_source,dp->d_name);
		sprintf(target,"%s/%s",dir_target,dp->d_name);

		if(copy(source,target,uid,gid)) {
			return(1);
		}
	}
	closedir(dirp);

	return(0);
}
