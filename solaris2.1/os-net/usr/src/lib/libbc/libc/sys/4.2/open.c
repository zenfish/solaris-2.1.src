#include <unistd.h>
#include <sys/fcntl.h>
#include <sys/errno.h>

extern int errno;
char dot_ptr[2] = {'.', '\0'};


open(path, flags, mode)
	char *path;
	int flags;
	int mode;
{
	return(bc_open(path, flags, mode));
}
	
bc_open(path, flags, mode)
	char *path;
	int flags;
	int mode;
{

	if ((path == (char*)0) || (path == (char*)-1)) {
		errno = EFAULT;
		return (-1);
	}
	if (*path == 0) 
		path = dot_ptr;

	if (flags & FNDELAY) {
		flags &= ~FNDELAY;
		flags |= O_NONBLOCK;
	}
	return(open_com(path, flags, mode));
}
