#include "chkpath.h"
#include <syscall.h>
#include <unistd.h>
#include <errno.h>
#include <sys/fcntl.h>
#include <sys/param.h>

extern int errno;

int truncate(path, length)
char	*path;
off_t	length;
{
	char buf[MAXPATHLEN+100], *cptr;
	int fd, ret=0; 

	CHKNULL(path);

	getrpath(path, buf, &cptr, sizeof(buf));

	if (strcmp(buf, "/etc/mtab") == 0 || strcmp(buf, "/etc/fstab") == 0) {
		errno = ENOENT;
		return(-1);
	}
	if ((fd = open(buf, O_WRONLY)) == -1) {
		return(-1);
	}
	
	if (ftruncate(fd, length) == -1) {
		close(fd);
		return(-1);
	}
	close(fd);
	return(0);
}

		
