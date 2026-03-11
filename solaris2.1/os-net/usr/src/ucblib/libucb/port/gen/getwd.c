#include <sys/errno.h>
#include <sys/param.h>

extern int errno;

char *getwd(pathname)
char *pathname;
{
	char *c, *getcwd();

	if ((c = getcwd(pathname, MAXPATHLEN+1)) == NULL) {
		if (errno == EACCES)
			strcpy(pathname,"getwd: A parent directory cannot be read");
		else if (errno == ERANGE)
			strcpy(pathname,"getwd: Buffer too small\n");
		else
			strcpy(pathname,"getwd: Failure occured");
		return(0);	
	}
	return(c);
}
