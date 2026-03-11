#include "../common/compat.h"
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <syscall.h>

/* If reading from the utmp file, map the data to the SunOS 4.1
 * format on the fly. 
 */

read(fd, buf, size)
int	fd;
char	*buf;
int	size;
{
	return(bc_read(fd, buf, size));
}


bc_read(fd, buf, size)
int	fd;
char	*buf;
int	size;
{
	int fds, ret, off;
	char *nbuf;
	
	if ((fds = fd_get(fd)) != -1) {
		size = getmodsize(size, sizeof(struct utmp), 
							sizeof(struct utmpx));

		if ((nbuf = (char *)malloc(size)) == NULL) {
			fprintf(stderr,"read: malloc failed\n");
			exit(-1);
		}
		
		if ((ret = _read(fds, nbuf, size)) == -1) {
			free(nbuf);
			return(-1);
		}

		to_utmp(buf, nbuf, ret);

		off = getmodsize(ret, sizeof(struct utmpx), 
						sizeof(struct compat_utmp));

		_syscall(SYS_lseek, fd, off, SEEK_CUR);

		ret = getmodsize(ret, sizeof(struct utmpx), 
						sizeof(struct utmp));

		free(nbuf);
	
		return(ret);

	}
	else return(_read(fd, buf, size));
}


to_utmp(buf, nbuf, len)
char	*buf, *nbuf;
int	len;
{
	struct utmp *ut;
	struct utmpx *utx;

	utx = (struct utmpx *) nbuf;
	ut  = (struct utmp  *) buf;

	while ((char *)utx < (nbuf + len)) {
		strncpy(ut->ut_line, utx->ut_line, sizeof(ut->ut_line));
                strncpy(ut->ut_name, utx->ut_user, sizeof(ut->ut_name));
                strncpy(ut->ut_host, utx->ut_host, sizeof(ut->ut_host));
                ut->ut_time = utx->ut_tv.tv_sec;
                utx++;
                ut++;
        }
}






