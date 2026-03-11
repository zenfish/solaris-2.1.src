#include <syscall.h>
#include <unistd.h>
#include <errno.h>
#include <sys/param.h>

extern int errno;

int creat_com(path, mode)
char	*path;
int	mode;
{
	char buf[MAXPATHLEN+100], *cptr;
	int ret=0; 

	getrpath(path, buf, &cptr, sizeof(buf));

	if (strcmp(buf, "/etc/mtab") == 0 || strcmp(buf, "/etc/fstab") == 0) {
		errno = ENOENT;
		return(-1);
	}
	if (strcmp(buf, "/var/adm/utmp") == 0 || 
			strcmp(buf, "/var/adm/wtmp") == 0) {
		if ((ret = _syscall(SYS_creat, buf, mode)) == -1) 
			return(-1);
		else {
			strcat(buf, "x");
			if (_syscall(SYS_creat, buf, mode) == -1)
				return(-1);
		}
		return(ret);
	}
	else
		return(_syscall(SYS_creat, buf, mode));
}

		
