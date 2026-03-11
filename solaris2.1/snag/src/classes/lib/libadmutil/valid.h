/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _VALID_H
#define _VALID_H

#pragma	ident	"@(#)valid.h	1.7	92/08/26 SMI"

#ifdef  __cplusplus
extern "C" {
#endif

#ifdef __STDC__
extern int valid_host_ip_addr(const char *);
extern int valid_ip_netmask(const char *);
extern int valid_ip_netnum(const char *);
extern int valid_host_ether_addr(const char *);
extern int valid_domainname(const char *);
extern int valid_hostname(const char *);
extern int valid_timezone(const char *);
extern int valid_gname(const char *);
extern int valid_gid(const char *);
extern int valid_uname(const char *);
extern int valid_home_path(const char *);
extern int valid_gcos(const char *);
extern int valid_int(const char *);
extern int valid_proto_name(const char *);
extern int valid_uid(const char *);
extern int valid_shell(const char *);
extern int valid_proto_num(const char *);
extern int valid_rpc_num(const char *);
extern int valid_rpc_name(const char *);
extern int valid_port_num(const char *);
extern int valid_service_name(const char *);
extern int valid_path(const char *);
extern int valid_auto_home_path(const char *);
extern int valid_bootparams_key(const char *);
extern int valid_group_members(const char *);
extern int valid_mail_alias(const char *);
extern int valid_netname(const char *);
extern int valid_passwd(const char *);
#else
extern int valid_host_ip_addr();
extern int valid_ip_netmask();
extern int valid_ip_netnum();
extern int valid_host_ether_addr();
extern int valid_domainname();
extern int valid_hostname();
extern int valid_timezone();
extern int valid_gname();
extern int valid_gid();
extern int valid_uname();
extern int valid_home_path();
extern int valid_gcos();
extern int valid_int();
extern int valid_proto_name();
extern int valid_uid();
extern int valid_shell();
extern int valid_proto_num();
extern int valid_rpc_num();
extern int valid_rpc_name();
extern int valid_port_num();
extern int valid_service_name();
extern int valid_path();
extern int valid_auto_home_path();
extern int valid_bootparams_key();
extern int valid_group_members();
extern int valid_mail_alias();
extern int valid_netname();
extern int valid_passwd();
#endif /* __STDC__ */

#ifdef  __cplusplus
}
#endif

#endif	/* !_VALID_H */

