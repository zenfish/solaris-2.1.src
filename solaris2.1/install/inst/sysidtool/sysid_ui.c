
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 * sysid_ui - network interface configuration tool (user interface only).
 *
 * sysid_ui is a test program that only cycles thru the user interface
 * screens.  Useful for testing/debugging the user interface without
 * changing the configuration of the system.
 */


/*
 * USED ONLY FOR RUNNING THE USER INTERFACE CODE EXCLUSIVELY.
 */

#pragma	ident	"@(#)sysid_ui.c	1.7	92/06/19 SMI"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sysidtool.h"

int	dispatch_flag = B_TRUE;

main()
{
	char	host[MAX_HOSTNAME+3];
	char	ip[MAX_IPADDR+3];
	char	nis[10];
	char	role[10];
	char	servername[MAX_HOSTNAME+3];
	char	server_addr[MAX_IPADDR+3];
	char	netmask[MAX_NETMASK+3];
	char	year[MAX_YEAR+3];
	char	month[MAX_MONTH+3];
	char	day[MAX_DAY+3];
	char	hour[MAX_HOUR+3];
	char	minute[MAX_MINUTE+3];
	char	timezone[MAX_TZ+3];
	char	domain[MAX_DOMAINNAME+3];
	char	termtype[MAX_TERM];
	char	passwd[MAX_PASSWORD+3];
	char	e_passwd[256];
	char	date[13];
	char	confirm_date[64];
	char	bcast[64];
	int	tmp_int;
	time_t	clock_val;
	struct tm *tp;
	int	subnet_item;
	int	net_item;
	int	ns_item;
	int	region_item;
	int	tz_item;
	int	save_item;
	int	bcast_item;
	Confirm_data list_data[9];
	int	num_items;

	strcpy(netmask, "255.255.255.0");

	servername[0] = server_addr[0] = host[0] = ip[0] = timezone[0]
		      = termtype[0] = nis[0] = role[0] = domain[0] = NULL;

	bcast_item = net_item = subnet_item = ns_item = region_item = tz_item = save_item = 0;

	/*
	 * Stage 0 - netinit.
	 */
	num_items = 0;
	get_locale();
	prompt_terminal(termtype);
	prompt_hostname(host);
	list_data[num_items].field_id = MSG(HOST_NAME);
	list_data[num_items++].value = host;
	if (prompt_isit_standalone(&net_item)) {
		list_data[num_items].field_id = MSG(NETWORKED);
		list_data[num_items++].value = MSG(NO);
	} else {
		list_data[num_items].field_id = MSG(NETWORKED);
		list_data[num_items++].value = MSG(YES);
	}
	prompt_hostIP(ip);
	list_data[num_items].field_id = MSG(IP_ADDRESS);
	list_data[num_items++].value = ip;
	prompt_confirm(list_data, num_items);

	goodbye(NETINIT);

	/*
	 * Stage 1 - nisinit
	 */
	num_items = 0;
	prompt_name_service(nis, &ns_item);
	list_data[num_items].field_id = MSG(NAME_SERVICE);
	list_data[num_items++].value = nis;
	prompt_domain(domain);
	list_data[num_items].field_id = MSG(DOMAIN_NAME);
	list_data[num_items++].value = domain;
	prompt_broadcast(bcast, &bcast_item);
	list_data[num_items].field_id = MSG(LOC_METHOD);
	list_data[num_items++].value =
		(strcmp(bcast, MSG(BROADCAST)) ?
			MSG(SPECNAME_S) : MSG(BROADCAST_S));
	prompt_nisservers(servername, server_addr);
	list_data[num_items].field_id = MSG(SERVERNAME);
	list_data[num_items++].value = servername;
	list_data[num_items].field_id = MSG(SERVER_ADDR);
	list_data[num_items++].value = server_addr;
	if (prompt_isit_subnet(&subnet_item)) {
		list_data[num_items].field_id = MSG(SUBNETTED);
		list_data[num_items++].value = MSG(YES);
	} else {
		list_data[num_items].field_id = MSG(SUBNETTED);
		list_data[num_items++].value = MSG(NO);
	}
	prompt_netmask(netmask);
	list_data[num_items].field_id = MSG(NETMASK);
	list_data[num_items++].value = netmask;
	prompt_confirm(list_data, num_items);

	goodbye(NISINIT);

	/*
	 * Stage 2 - sysinit
	 */
	num_items = 0;
	prompt_timezone(timezone, &region_item, &tz_item);
	list_data[num_items].field_id = MSG(TIMEZONE);
	list_data[num_items++].value = timezone;
	(void) time(&clock_val);
	tp = localtime(&clock_val);
	tmp_int = tp->tm_mon + 1;
	sprintf(year, "19%02d", tp->tm_year);
	sprintf(month, "%02d", tmp_int);
	sprintf(day, "%02d", tp->tm_mday);
	sprintf(hour, "%02d", tp->tm_hour);
	sprintf(minute, "%02d", tp->tm_min);
	prompt_date(year, month, day, hour, minute);
	tp->tm_year = atoi(year+2); 
	tp->tm_mon = atoi(month)-1;
	tp->tm_mday = atoi(day);
	tp->tm_hour = atoi(hour);
	tp->tm_min = atoi(minute);
	strftime(confirm_date, sizeof(confirm_date), "%x %R", tp);
	list_data[num_items].field_id = MSG(DATE_AND_TIME);
	list_data[num_items++].value = confirm_date;
	if (prompt_save_NIS(&save_item)) {
		list_data[num_items].field_id = MSG(SAVE_TO_NIS);
		list_data[num_items++].value = MSG(YES);
	} else {
		list_data[num_items].field_id = MSG(SAVE_TO_NIS);
		list_data[num_items++].value = MSG(NO);
	}
	prompt_confirm(list_data, num_items);
	prompt_password(passwd, e_passwd);

	goodbye(SYSINIT);
	end_curses();

	(void) exit(0);

	/* NOTREACHED */
}
