#include <unistd.h>
#include <sys/types.h>
#include <sys/dirent.h>
#include <sys/syscall.h>
#include <sys/param.h>
#include <sys/errno.h>

#define	ALIGN	4

extern int errno;

struct n_dirent{
	unsigned long	d_ino;
	long		d_off;
	unsigned short	d_reclen;
	char		d_name[1];
};


int getdents(fd, buf, bytes)
int fd;
char *buf;
int bytes;
{
	return(bc_getdents(fd, buf, bytes));
}


int bc_getdents(fd, buf, bytes)
int fd;
char *buf;
int bytes;
{
	int ret, nbytes;
	char *nbuf;
	struct dirent *dir;
	struct n_dirent *ndir;
	int count=0;
	
	if (buf == (char *)0 || buf == (char *)-1) {
		errno = EFAULT;
		return(-1);
	}

	if ((nbytes = (bytes / sizeof(struct dirent)) * 
			sizeof(struct n_dirent)) == 0) {
		errno = EINVAL;
		return(-1);
	}

	if ((nbuf = (char *)malloc(nbytes)) == NULL) {
		return(-1);
	}
	
	if ((ret = _syscall(SYS_getdents, fd, nbuf, nbytes)) == -1) {
		free(nbuf);
		return(ret);
	}

	dir = (struct dirent *)buf;
	ndir = (struct n_dirent *)nbuf;	/* source directory format */

	while ((((char *)dir) + sizeof(struct n_dirent) +
		strlen(ndir->d_name) + ALIGN < (buf + bytes)) &&
	       ((char *)ndir + sizeof(struct n_dirent) <= (nbuf + ret))) { 

		dir->d_off = ndir->d_off;
		dir->d_fileno = ndir->d_ino;	/* NOT VALID */
		dir->d_namlen = strlen(ndir->d_name);
		dir->d_reclen = (short)((sizeof(struct dirent) - MAXNAMLEN + 
		    dir->d_namlen + ALIGN) & -ALIGN);
		strncpy(dir->d_name, ndir->d_name, dir->d_namlen);
		dir->d_name[dir->d_namlen] = '\0';

		count += dir->d_reclen;
		dir  = (struct dirent *)((char *)dir + 
				    ((int)( dir->d_reclen)));
		ndir = (struct n_dirent *)((char *)ndir +
				    ((int)(ndir->d_reclen)));
	}

	free(nbuf);
	return(count);
}
