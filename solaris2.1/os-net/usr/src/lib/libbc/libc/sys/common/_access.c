#include <syscall.h>
#include <unistd.h>
#include <sys/param.h>

int access_com(path, mode)
char	*path;
int	mode;
{
	char buf[MAXPATHLEN+100], *cptr;
	int ret=0; 


	getrpath(path, buf, &cptr, sizeof(buf));

	if (strcmp(buf, "/etc/mtab") == 0 || strcmp(buf, "/etc/fstab") == 0) {
		if (mode == W_OK || mode == X_OK)
			return(-1);
		else return(0);
	}
	else if (strcmp(buf, "/var/adm/utmp") == 0 || 
			strcmp(buf, "/var/adm/wtmp") == 0) {
		if ((ret = _syscall(SYS_access, buf, mode)) == -1) 
			return(-1);
		else {
			strcat(buf, "x");
			if (_syscall(SYS_access, buf, mode) == -1)
				return(-1);
		}
		return(ret);
	}
	else
		return(_syscall(SYS_access, buf, mode));
}

		
