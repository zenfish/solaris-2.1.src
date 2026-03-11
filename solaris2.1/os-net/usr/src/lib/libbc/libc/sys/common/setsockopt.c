#include <sys/types.h>
#include <sys/socket.h>

extern int	errno;

setsockopt(s, level, optname, optval, optlen)
register int	s;
register int	level;
register int	optname;
register char	*optval;
register int	optlen;
{
	int	a;

	if (level == SOL_SOCKET)
		switch (optname) {
		case SO_DONTLINGER: {
			struct linger ling;
			ling.l_onoff = 0;
			if ((a = _setsockopt(s, level, SO_LINGER, &ling,
			    sizeof (struct linger))) == -1)
				maperror(errno);
			return (a);
		}

		case SO_LINGER:
			if  (optlen == sizeof (int)) {
				struct linger ling;
				ling.l_onoff = 1;
				ling.l_linger = (int)*optval;
				if ((a = _setsockopt(s, level, SO_LINGER, &ling,
				    sizeof (struct linger))) == -1)
					maperror(errno);
				return (a);
			}
		case SO_DEBUG:
		case SO_KEEPALIVE:
		case SO_DONTROUTE:
		case SO_USELOOPBACK:
		case SO_REUSEADDR:
			if (!optval) {
				int val = 1;
				if ((a = _setsockopt(s, level, optname, &val,
				    sizeof (int))) == -1)
					maperror(errno);
				return (a);
			}
		}
	if ((a = _setsockopt(s, level, optname, optval, optlen)) == -1)
		maperror(errno);
	return(a);
}
