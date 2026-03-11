/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)cppath.c	1.7	92/07/14 SMI"       /* SVr4.0 1.7 */

/*  5-20-92	added newroot function */

#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <utime.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <locale.h>
#include <pkglocs.h>
#include <errno.h>
#include <fcntl.h> /* bug # 1081861 Install too slow */

extern int	errno;

extern void	progerr(),
		logerr(),
		echo();
extern int	mkdir(),
		unlink(),
		access();

#define MSG_IMPDIR	"%s <implied directory>"
#define WRN_RENAME	"WARNING: unable to rename <%s>"
#define MSG_RENAME	"- file left in indeterminate state"
#define ERR_STAT	"unable to stat <%s>"
#define MSG_PROCMV	"- executing process moved to <%s>"
#define ERR_READ	"unable to open <%s> for reading"
#define ERR_WRITE	"unable to open <%s> for writing"
#define ERR_OUTPUT	"error while writing file <%s>"
#define ERR_UNLINK	"unable to unlink <%s>"
#define ERR_LOG		"unable to open logfile <%s>"
#define ERR_UTIME	"unable to reset access/modification time of <%s>"
#define ERR_MKDIR	"unable to create directory <%s>"

/* bug # 1081861 */
#define ERR_MEMORY      "malloc(%d) for <%s> failed"
#define ERR_INPUT       "error while reading file <%s>"

static FILE	*logfp;
static char	*linknam;
static int	errflg = 0;

/* bug # 1081861 */
static  int     writefile();
static  char    *io_buffer = NULL;
static  long    io_buffer_size = -1;
 
extern  int     debug;
extern  int     silent;
extern  char    *rw_block_size;
 
extern  char    *malloc();
extern  char	*get_PKGADM();

cppath(dsp, f1, f2)
int	dsp;
char *f1, *f2;
{
	struct stat status;
	struct utimbuf times;
/* bug # 1081861 */
        int     fp1, fp2;
        long    bytes_read;

	int	c;
	char	busylog[PATH_MAX];


	if(stat(f1, &status)) {
		progerr(gettext(ERR_STAT), f1);
		errflg++;
		return(1);
	}
	times.actime = status.st_atime;
	times.modtime = status.st_mtime;

/* bug # 1081861 */

        if (io_buffer_size == -1) {
            if (rw_block_size) {
                if ((io_buffer_size = atoi(rw_block_size)) <= 0)
		    io_buffer_size = status.st_blksize;
            } else
                io_buffer_size = status.st_blksize;
        }
 
        if (io_buffer == NULL) {
            if ((io_buffer = malloc(io_buffer_size)) == NULL) {
                progerr(gettext(ERR_MEMORY), io_buffer_size, "io_buffer");
                errflg++;
                return(1);
            }
        }
 
        if((fp1 = open(f1, O_RDONLY, 0666)) == -1) {
                progerr(gettext(ERR_READ), f1);
                errflg++;
                return(1);
        }
        if((fp2 = writefile(dsp, f2)) == -1) {
                (void) close(fp1);
                return(1);
        }
 
        while ((bytes_read = read(fp1, io_buffer, io_buffer_size)) > 0) {
            if (write(fp2, io_buffer, bytes_read) != bytes_read) {
                progerr(gettext(ERR_OUTPUT), f2);
                (void) close(fp1);
                (void) close(fp2);
                return(1);
            }
        }
        if (bytes_read < 0) {
            progerr(gettext(ERR_INPUT), f1);
            errflg++;
            (void) close(fp1);
            (void) close(fp2);
            return(1);
        }
 
        (void) close(fp1);
        (void) close(fp2);

	if(linknam) {
		if(unlink(linknam)) {
			if(errno == ETXTBSY)
				logerr(MSG_PROCMV, linknam);
			else {
				progerr(gettext(ERR_UNLINK), linknam);
				errflg++;
			}
			if(!logfp) {
				(void) sprintf(busylog, "%s/textbusy", get_PKGADM());
				if((logfp = fopen(busylog, "a")) == NULL) {
					progerr(gettext(ERR_LOG), busylog);
					errflg++;
				} else
					(void) fprintf(logfp, "%s\n", linknam);
			} else
				(void) fprintf(logfp, "%s\n", linknam);
		}
	}
	if(utime(f2, &times)) {
		progerr(gettext(ERR_UTIME), f2);
		errflg++;
		return(1);
	}
	return(0);
}

static int
fixpath(dspmode, file)
int	dspmode;
char *file;
{
	char *pt;
	int found;

	found = 0;
	for(pt=file; *pt; pt++) {
		if((*pt == '/') && (pt != file)) {
			*pt = '\0';
			if(access(file, 0)) {
				if(mkdir(file, 0755)) {
					progerr(gettext(ERR_MKDIR), file);
					*pt = '/';
					return(1);
				}
				if(dspmode)
					echo(MSG_IMPDIR, file);
				found++;
			}
			*pt = '/';
		}
	}
	return(!found);
}

/* bug # 1081861 */
static int
writefile(dsp, file)
int	dsp;
char *file;

{
/* bug # 1081861 */
        int fp = -1;
	char *pt, dirname[512];

	if(access(file, 0) == 0) {
		/* link the file to be copied to a temporary
		 * name in case it is executing or it is
		 * being written/used (e.g., a shell script
		 * currently being executed 
		 */
		(void) strcpy(dirname, file);
		if(pt = strrchr(dirname, '/'))
			*pt++ = '\0';
		else {
			(void) strcpy(dirname, ".");
			pt = file;
		}

		/* we won't be able to link files we can't read */
		linknam = tempnam(dirname, pt);
		if(!linknam || rename(file, linknam)) {
			logerr(WRN_RENAME, file);
			linknam = NULL;
		}
/* bug # 1081861 */
                if((fp = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0666)) == -1) {
                        progerr(gettext(ERR_WRITE), file);
                        /* try to relink file */
                        if(!linknam || rename(linknam, file))
                                logerr(MSG_RENAME);
                        errflg++;
                }
	} else {
		linknam = NULL;
/* bug # 1081861 */
                if((fp = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0666)) == -1) {
                        if(fixpath(dsp, file) == 0) {
                                if((fp = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0666)) == -1) {
                                        progerr(gettext(ERR_WRITE), file);
                                        errflg++;
                                }
                        }
                }
	}
	return(fp);
}
