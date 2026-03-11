/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)valid.c	1.15	92/08/26 SMI"

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <arpa/nameser.h>
#include <string.h>
#include <netinet/in.h>
#include <netdb.h>
#include <userdefs.h>
#include <tzfile.h>

#define IPADDR_CHARS	"0123456789."
#define	ETHERADDR_CHARS	"0123456789abcdefABCDEF:"

#define valid_ip_fmt(ia, a) \
((strspn(ia, IPADDR_CHARS) == strlen(ia)) && (ia[strlen(ia) - 1] != '.') && \
 (sscanf(ia, "%d.%d.%d.%d.%d", &a[0], &a[1], &a[2], &a[3], &a[4]) == 4))


int 
valid_host_ip_addr(const char *ip_addr)
{
	int aa[5];
	int i;

	if (valid_ip_fmt(ip_addr, aa)) {
		for (i = 0; i < 4; i++)
			if (aa[i] >= 255)
				return (0);
		return (1);
	}

	return (0);
}

int
valid_ip_netmask(char *netmask)
{
	int aa[5];
	int i;

	if (valid_ip_fmt(netmask, aa)) {
		for (i = 0; i < 4; i++)
			if (aa[i] > 255)
				return (0);
		return (1);
	}
	return (0);
}

int
valid_ip_netnum(const char *netnum)
{
	int aa[5];
	struct in_addr ia;
	int local;
	int i;
	char buf[30];

	strcpy(buf, netnum);
	if (!valid_ip_fmt(buf, aa)) {
		for (i = 3; i > 0; --i) {
			strcat(buf, ".0");
			if (valid_ip_fmt(buf, aa))
				break;
		}
		if (i == 0)
			return (0);
	}
	for (i = 0; i < 4; i++)
		if (aa[i] >= 255)
			return (0);
	return (1);
}

int
valid_host_ether_addr(const char *eaddr)
{
	int i;
	int addr[7];
	int mask = 0xff;

	if ((strspn(eaddr, ETHERADDR_CHARS) != strlen(eaddr)) ||
	    (eaddr[strlen(eaddr) - 1] == ':') ||
	    (sscanf(eaddr, "%x:%x:%x:%x:%x:%x:%x", &addr[0], &addr[1], &addr[2],
	      &addr[3], &addr[4], &addr[5], &addr[6]) != 6))
		return (0);
	else {
		for (i = 0; i < 6; i++)
			if (addr[i] > 0xff)
				return (0);
			else
				mask &= addr[i];
		if (mask == 0xff)
			return (0);
	}

	return (1);
}

/*
 * valid_domainname - ensure that a domain name follows the recommended syntax from
 * 	RFC 1035, section 2.3.1.
 */

int
valid_domainname(const char *domain)
{
	char str[MAXDNAME];
	char *cp;
	int l;

	if (((l = strlen(domain)) < sizeof(str)) && (l > 0) &&
	    (sscanf(domain, "%[0-9a-zA-Z._-]", str) == 1) &&
	    (*domain != '-') && (domain[l - 1] != '-') &&
	    (strcmp(str, domain) == 0)) {
		for (cp = strtok(str, "."); cp != NULL; cp = strtok(NULL, "."))
			if (strlen(cp) > (size_t)MAXLABEL)
				return (0);
		return (1);
	} else
		return (0);
}

/*
 * valid_hostname - ensure that a hostname is compliant with RFC 952+1123.  Summary:
 *	Hostname must be less than MAXHOSTNAMELEN and greater than 1 char in length.
 *	Must contain only alphanumerics plus '-', and may not begin or end with '-'.
 */

int
valid_hostname(const char *hostname)
{	
	char str[MAXHOSTNAMELEN];
	int l;
	char *cp;
	
	if (((l = strlen(hostname)) < sizeof(str)) && (l > 1) &&
	    (sscanf(hostname, "%[0-9a-zA-Z._-]", str) == 1) &&
	    (*hostname != '-') && (hostname[l - 1] != '-') &&
	    (strcmp(str, hostname) == 0)) {
		for (cp = strtok(str, "."); cp != NULL; cp = strtok(NULL, "."))
			if (strlen(cp) > (size_t)MAXLABEL)
				return (0);
		return (1);
	} else
		return (0);
}

/*
 * valid_timezone - ensure that we have clock adjustment rules for the requested
 * timezone.
 */
int
valid_timezone(const char *timezone)
{
	char path[MAXPATHLEN];
	struct stat stat_buf;

	sprintf(path, "%s/%s", TZDIR, timezone);
	if ((stat(path, &stat_buf) == 0) && ((stat_buf.st_mode & S_IFMT) == S_IFREG))
		return (1);
	else
		return (0);
}

/*
 * valid_gname - ensure that a group name has valid syntax.  Keep consistent with
 * grpck(1).
 */
int
valid_gname(const char *gname)
{
	char *cp;
	
	if ((int) strlen(gname) < MAXGLEN) {
		for(cp = (char *)gname; *cp != '\0'; ++cp)
			if (!(islower(*cp) || isdigit(*cp)))
				return (0);
		return (1);
	} else
		return (0);
}

/*
 * valid_uname - ensure that a user name is valid.  Rules should be consistent with pwck(1).
 */
int
valid_uname(const char *uname)
{
	int lc = 0;
	int i;
	
	if ((uname[0] == '+') || (uname[0] == '-'))
		return (1);
	if ((int)strlen(uname) < MAXGLEN) {
		if (!isalpha(*uname))
			return (0);
		for (i = 0; uname[i] != '\0'; ++i) {
			if (!isalnum(uname[i]))
				return (0);
			if (islower(uname[i]))
				++lc;
		}
		if (lc == 0)
			return (0);
		else
			return (1);
	} else
		return (0);
}

/*
 * valid_gid - ensure that a group id is valid
 */
int
valid_gid(const char *gid)
{
	long val;
	char *cp;
	
	val = strtol(gid, &cp, 10);
	if ((cp == &gid[strlen(gid)]) && (val <= MAXUID))
		return (1);
	else
		return (0);
}

/*
 * _valid_pw_path - ensure that a path is OK for the passwd file.
 */
int
_valid_pw_path(const char *path)
{
	char *cp;

	for (cp = (char *)path; *cp != '\0'; ++cp)
		if (!isprint(*cp) || (*cp == ':'))
			return (0);
	return (1);
}

/*
 * valid_gcos - ensure that a gcos field is valid for the passwd file.
 */
int
valid_gcos(const char *gcos)
{

	if (strchr(gcos, ':') == NULL)
		return (1);
	else
		return (0);
}

/*
 * valid_int - ensure that a string parameter is a valid integer
 */
int
valid_int(const char *string)
{
	long val;
	char *cp;
	
	val = strtol(string, &cp, 10);
	if (cp == &string[strlen(string)])
		return (1);
	else
		return (0);
}

/*
 * valid_proto_name - ensure that a protocol name is valid for the protocols file.
 */
int
valid_proto_name(const char *name)
{

	char *cp;
	
	for (cp = (char *)name; *cp != '\0'; ++cp)
		if (!isprint(*cp) || isspace(*cp) || (*cp == '#'))
			return (0);
	return (1);
}

/*
 * valid_uid - ensure that a uid is valid.
 */
int
valid_uid(const char *uid)
{
	return (valid_gid(uid));
}

/*
 * valid_shell - ensure that a shell name is valid.
 */
int
valid_shell(const char *shell)
{
	return (_valid_pw_path(shell));
}

/*
 * valid_proto_num - ensure that a protocol number is valid
 */
int
valid_proto_num(const char *pnum)
{
	return (valid_int(pnum));
}

/*
 * valid_rpc_num - ensure that an rpc number is valid.
 */
int
valid_rpc_num(const char *rnum)
{
	return (valid_int(rnum));
}

/*
 * valid_rpc_name - ensure that an rpc program name is valid.
 */
int
valid_rpc_name(const char *rpcname)
{
	return (valid_proto_name(rpcname));
}

/*
 * valid_port_num - ensure that a service port number is valid.
 */
int
valid_port_num(const char *pnum)
{
	return (valid_int(pnum));
}

/*
 * valid_service_name - ensure that a service name is valid.
 */
int
valid_service_name(const char *servname)
{
	return (valid_proto_name(servname));
}

/*
 * valid_home_path - ensure that a home directory pathname is valid.
 */
int
valid_home_path(const char *path)
{
	return (_valid_pw_path(path));
}

/*
 * valid_path - ensure that a pathname is valid.
 */
int
valid_path(const char *path)
{
	return (_valid_pw_path(path));
}

/*
 * valid_auto_home_path - ensure that a pathname for auto_home is valid.
 */
int
valid_auto_home_path(const char *path)
{
	char *cp, *pp;
	
	pp = strdup(path);
	cp = strtok(pp, ":");
	if ((cp == NULL) || !valid_hostname(cp)) {
		free(pp);
		return (-1);
	}
	cp = strtok(NULL, ":");
	if ((cp == NULL) || !_valid_pw_path(cp)) {
		free(pp);
		return (-1);
	}
	free(pp);
	return (0);
}

/*
 * valid_bootparams_key - ensure that the key value for bootparams is valid.
 */
int
valid_bootparams_key(const char *key)
{
	if (!strcmp(key, "*"))
		return (1);
	else
		return (valid_hostname(key));
}

/*
 * valid_group_members - ensure that a members list for the group table is
 * valid.
 */
int
valid_group_members(const char *members)
{
	int i;

	for (i = 0; i < (int)strlen(members) ; ++i) {
		if (!isalnum(members[i]) && !isspace(members[i]) &&
		    (members[i] != ','))
			return (0);
	}
	return (1);
}

/*
 * valid_mail_alias - ensure that a mail alias is valid.
 */
int
valid_mail_alias(const char *alias)
{
	if ((strchr(alias, '#') != NULL) || (strchr(alias, ':') != NULL))
		return (0);
	else
		return (1);
}

/*
 * valid_netname - ensure that a network name is valid.
 */
int
valid_netname(const char *net)
{
	return (valid_hostname(net));
}

/*
 * valid_passwd - ensure that a password is valid.
 */
int
valid_passwd(const char *pw)
{
	return ((strchr(pw, ':') == NULL) ? 1 : 0);
}
