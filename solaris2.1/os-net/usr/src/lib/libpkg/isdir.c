/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*LINTLIBRARY*/
#ident	"@(#)isdir.c	1.4	92/07/14 SMI"	/* SVr4.0  1.3	*/ 

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <archives.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>

extern char	*gettext();

isdir(path)
char *path;
{
	struct stat statbuf;

	if(!stat(path, &statbuf) && ((statbuf.st_mode & S_IFMT) == S_IFDIR))
		return(0);
	return(1);
}

isfile(dir, file)
char *dir;
char *file;
{
	struct stat statbuf;
	char	path[PATH_MAX];

	if(dir) {
		(void) sprintf(path, "%s/%s", dir, file);
		file = path;
	}

	if(!stat(file, &statbuf) && (statbuf.st_mode & S_IFREG))
		return(0);
	return(1);
}


iscpio(char *path, int *iscomp)
{
    /*
     * Compressed File Header.
     */
    unsigned char magic_header[] = { "\037\235" };      /* 1F 9D */

    /*
     * Defines for third byte of compression header.
     */
#   define BIT_MASK        0x1f
#   define BLOCK_MASK      0x80
#   define ERR_ISCPIO_OPEN	"iscpio(): open(%s) failed!"
#   define ERR_ISCPIO_FSTAT	"iscpio(): fstat(%s) failed!"
#   define ERR_ISCPIO_READ	"iscpio(): read(%s) failed!"
#   define ERR_ISCPIO_NOCPIO	"iscpio(): <%s> is not a cpio archive!"

    static union {
	short int   b_magic;
	char        c_magic[CMS_LEN];
    }           cpio_magic;

    struct stat statb;
    int         fd;


    *iscomp = 0;

    if ((fd = open(path, O_RDONLY, 0)) == -1) {
	if (errno != ENOENT) {
	    perror("");
	    fprintf(stderr, gettext(ERR_ISCPIO_OPEN), path);
	}
	return 0;
    } else {
	if (fstat(fd, &statb) == -1) {
	    perror("");
	    fprintf(stderr, gettext(ERR_ISCPIO_FSTAT), path);
	    (void) close(fd);
	    return 0;
	} else {
	    if (S_ISREG(statb.st_mode)) {	/* Must be a file */
		if (read(fd, cpio_magic.c_magic,
			 sizeof(cpio_magic.c_magic)) !=
		    sizeof(cpio_magic.c_magic)) {
		    perror("");
		    fprintf(stderr, gettext(ERR_ISCPIO_READ), path);
		    (void) close(fd);
		    return 0;
		}
		/*
		 * Try to determine if the file is a compressed file, if
		 * that fails, try to determine if it is a cpio archive,
		 * if that fails, then we fail!
		 */
		if ((unsigned char) cpio_magic.c_magic[0] == magic_header[0] &&
		    (unsigned char) cpio_magic.c_magic[1] == magic_header[1] &&
		    (((unsigned char) cpio_magic.c_magic[2] & BLOCK_MASK) == BLOCK_MASK ||
		     ((unsigned char) cpio_magic.c_magic[2] & BIT_MASK) == BIT_MASK)) {
		    *iscomp = 1;
		    (void) close(fd);
		    return 1;
		} else if (cpio_magic.b_magic != CMN_BIN &&
			   strcmp(cpio_magic.c_magic, CMS_ASC) != 0 &&
			   strcmp(cpio_magic.c_magic, CMS_CHR) != 0 &&
			   strcmp(cpio_magic.c_magic, CMS_CRC) != 0) {
		    fprintf(stderr, gettext(ERR_ISCPIO_NOCPIO), path);
		    (void) close(fd);
		    return 0;
		}
		(void) close(fd);
		return 1;

	    }else
		return 0;
	}
    }
}
