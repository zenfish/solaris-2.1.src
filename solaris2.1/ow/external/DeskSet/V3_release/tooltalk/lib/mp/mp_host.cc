/*
 *
 * mp_host.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <sys/types.h>
#include <mp/mp_host.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <netinet/in.h>

#if defined(SVR4)
#define inet_addr	_Tt_undeclare_inet_addr
#endif /* SVR4 */

#include <arpa/inet.h>

#if defined(SVR4)
#undef inet_addr
extern "C" unsigned long inet_addr(char *);
#endif /* SVR4 */

#include <string.h>
#include <osfcn.h>

#define		IP_QUALIFIER	"tcp"
#define		TLI_QUALIFIER	"tli"

#if defined(SYSV)
#include <sys/utsname.h>
#endif /* SYSV */


/* 
 * Null constructor.
 */
_Tt_host::
_Tt_host()
{
	_addr = (char *)0;
	_name = (char *)0;
	_netname = (char *)0;
}


/* 
 * Destructor. Sets _name to NULL so that reference counting can free up the
 * space if possible.
 */
_Tt_host::
~_Tt_host()
{
	_addr = (char *)0;
	_name = (char *)0;
	_netname = (char *)0;
}


/* 
 * Initializes a _Tt_host object from a hostent structure which is the
 * standard structure returned by gethostbyaddr and gethostbyname.
 */
int _Tt_host::
init_from_hostent(hostent *h)
{
	char		str[40];
	char		*ip_addr;

	if (h != (hostent *)0) {
		_name = h->h_name;
		_addr.set((const unsigned char *)h->h_addr, h->h_length);
		ip_addr = (char *)_addr;
		sprintf(str, "%d.%d.%d.%d",
		       (int)((unsigned char *)ip_addr)[0],
		       (int)((unsigned char *)ip_addr)[1],
		       (int)((unsigned char *)ip_addr)[2],
		       (int)((unsigned char *)ip_addr)[3]);
		_string_address = str;
		// We use the ip address but we qualify it with the
		// keyword IP_QUALIFIER so that SVR4 clients can
		// interoperate with this name.

		_name = h->h_name;
		_netname = IP_QUALIFIER;
		_netname = _netname.cat(":").cat(_string_address);
		return(1);
	} else {
		return(0);
	}
}


/* 
 * Initializes a _Tt_host object from an IP address.
 * 
 * --> This method should attempt to cache results as much as possible to
 * avoid repeated calls to gethostbyaddr (which may, in the abscence of
 * DNS trigger YP lookups).
 */
int _Tt_host::
init_byaddr(_Tt_string addr)
{
	return(init_from_hostent(gethostbyaddr((char *)addr, 4, AF_INET)));
}


/* 
 * Initializes a _Tt_host object from a string representing the host
 * address in Internet '.' notation.
 */
int _Tt_host::
init_bystringaddr(_Tt_string addr)
{
	
	unsigned long	*ip_address = (unsigned long *)malloc(sizeof(unsigned long));

	*ip_address = inet_addr((char *)addr);
	if (*ip_address == -1) {
		return(0);
	}
	_addr.set((const unsigned char *)ip_address, 4);
	if (! init_from_hostent(gethostbyaddr((char *)_addr, 4, AF_INET))) {
		// given an ip address we can still communicate with
		// this host but we may not know it's name
		_string_address = addr;
		_netname = IP_QUALIFIER;
		_netname = _netname.cat(":").cat(_string_address);
		// we couldn't find out the name of the host so we'll
		// just call it by it's ip address
		_name = addr;
	}
	return(1);
}


/* 
 * Initializes a _Tt_host object from a host name.
 * 
 */
int _Tt_host::
init_byname(_Tt_string name)
{
	char		host[MAXHOSTNAMELEN];
	_Tt_string	qual;
	int		n;
	hostent		*h;

	if (name.len() == 0) {
#if defined(SYSV)
		struct utsname	uts_name;
		if (uname(&uts_name) >= 0) {
			strncpy(host, uts_name.nodename, MAXHOSTNAMELEN);
		} else {
#else
		if (gethostname(host, MAXHOSTNAMELEN) != 0) {
#endif /* SYSV */
			return(0);
		}
		_name = host;
	} else {
		n = name.index(':');
		if (n == -1) {
			// unqualified name
			strcpy(host, (char *)name);
			_name = host;
		} else {
			qual = name.left(n);
			name = name.mid(n+1, name.len());
			if (qual == IP_QUALIFIER) {
				return(init_bystringaddr(name));
			} else if (qual == TLI_QUALIFIER) {
				strcpy(host, (char *)name);
			} else {
				// unknown qualifier!
				return(0);
			}
		}
	}
	if (!(h=gethostbyname(host))) {
		return(init_bystringaddr(host));
	} else {
		return(init_from_hostent(h));
	}
}


/* 
 * Returns the length of the host address.
 */
int _Tt_host::
addr_length()
{
	return(_addr.len());
}


/* 
 * Returns a string representing the host address in Internet '.'
 * notation. 
 */
_Tt_string  _Tt_host::
stringaddr()
{
	return(_string_address);
}


/* 
 * Returns the hostname of the _Tt_host object.
 * 
 */
_Tt_string  _Tt_host::
name()
{
	return(_name);
}


/* 
 * Returns the netname for this hostname which is made up of:
 * 
 *  IP_QUALIFIER:<ip_address>
 *  TLI_QUALIFIER:<fully_qualified_hostname>
 */
_Tt_string _Tt_host::
netname()
{
	return(_netname);
}


/* 
 * Returns the IP address of a _Tt_host object.
 */
_Tt_string  _Tt_host::
addr()
{
	return(_addr);
}



bool_t _Tt_host::
xdr(XDR *xdrs)
{
	return(_addr.xdr(xdrs));
}

_Tt_string
_tt_host_addr(_Tt_object_ptr &o)
{
	return(((_Tt_host *)o.c_pointer())->addr());
}


_Tt_string
_tt_host_name(_Tt_object_ptr &o)
{
	return(((_Tt_host *)o.c_pointer())->name());
}
