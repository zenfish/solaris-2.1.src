#include <sys/types.h>
#include <sys/socket.h>

extern int	errno;

connect(s, name, namelen)
int	s;
struct sockaddr *name;
int	namelen;
{
	int	a;
	if ((a = _connect(s, name, namelen)) == -1)
		maperror(errno);
	return(a);
}


