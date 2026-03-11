#include "../common/compat.h"
#include <stdio.h>
#include <sys/errno.h>
#include <sys/types.h>
#include <unistd.h>


/*
 * If writing to a utmp-like file, map the utmp structure to
 * new format on the fly.
 */
extern int errno;

write(fd, buf, size)
int	fd;
char	*buf;
int	size;
{
	return(bc_write(fd, buf, size));
}

bc_write(fd, buf, size)
int	fd;
char	*buf;
int	size;
{
	int fds, ret, off;
	int nsize;
	char *nbuf;
	
	if ((fds = fd_get(fd)) != -1) {
		nsize = getmodsize(size, sizeof(struct utmp), 
							sizeof(struct utmpx));

		if ((nbuf = (char *)malloc(nsize)) == NULL) {
			fprintf(stderr,"read: malloc failed\n");
			exit(-1);
		}
		
		memset(nbuf, '\0', nsize);

		ret = conv2utmpx(nbuf, buf, size);

		if ((ret = _write(fds, nbuf, ret)) == -1) {
			if (errno == EAGAIN)
				errno = EWOULDBLOCK;
			free(nbuf);
			return(-1);
		}

		memset(nbuf, '\0', nsize);

		ret = conv2utmp(nbuf, buf, size);

		if ((ret = _write(fd, nbuf, ret)) == -1)
			return(-1);

		free(nbuf);
	
		ret = getmodsize(ret, sizeof(struct compat_utmp), 
						sizeof(struct utmp));

		return(ret);

	}
	else {
		if ((ret = _write(fd, buf, size)) == -1)
			if (errno == EAGAIN)
				errno = EWOULDBLOCK;
		return(ret);
	}
}

/* From SunOS/SVR4 utmp.h */
#define USER_PROCESS 7
#define DEAD_PROCESS 8


conv2utmp(nbuf, buf, len)
char    *nbuf, *buf;
int     len;
{
        struct utmp *ut;
        struct compat_utmp *cut;
 
        cut = (struct compat_utmp *) nbuf;
        ut  = (struct utmp  *) buf;
 
        while ((char *)ut < (buf + len)) {
                strcpy(cut->ut_user, ut->ut_name);
                memset(cut->ut_id, '\0', sizeof(cut->ut_id));
                strcpy(cut->ut_line, ut->ut_line);
                cut->ut_pid = 0;
		if (strcmp(cut->ut_user, "") == 0) 
			cut->ut_type = DEAD_PROCESS;
		else
			cut->ut_type = USER_PROCESS;	
                cut->ut_exit.e_termination = 0;
                cut->ut_exit.e_exit = 0;
                cut->ut_time = ut->ut_time;
                ut++;
                cut++;
        }
        return((char *) cut - nbuf);
} 

conv2utmpx(nbuf, buf, len)
char	*nbuf, *buf;
int	len;
{
	struct utmp *ut;
	struct utmpx *utx;

	utx = (struct utmpx *) nbuf;
	ut  = (struct utmp  *) buf;

	while ((char *)ut < (buf + len)) {
                strcpy(utx->ut_user, ut->ut_name);
		memset(utx->ut_id, '\0', sizeof(utx->ut_id));
		strcpy(utx->ut_line, ut->ut_line);
		utx->ut_pid = 0;
		if ((strcmp(utx->ut_user, "") == 0) && 
			(strcmp(utx->ut_host, "") == 0))
			utx->ut_type = DEAD_PROCESS;
		else
			utx->ut_type = USER_PROCESS;	
		utx->ut_exit.e_termination = 0;
		utx->ut_exit.e_exit = 0;
		utx->ut_tv.tv_sec = ut->ut_time;
		utx->ut_tv.tv_usec = 0;
		utx->ut_session = 0;
		utx->ut_syslen = sizeof(ut->ut_name) + 1;
		strcpy(utx->ut_host, ut->ut_host);
		ut++;
		utx++;	
	}
	return((char *) utx - nbuf);
}
