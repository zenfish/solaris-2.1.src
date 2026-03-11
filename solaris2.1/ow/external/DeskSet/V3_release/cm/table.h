/* static  char sccsid[] = "@(#)table.h 2.8 92/07/14 Copyr 1991 Sun Microsystems, Inc.";
 *
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

/*	table.h
	interface over the main data structure for abstraction.  */


/*********	Public Types & Procs:  ***************/
/*	target = name@host = desination calendar     */

typedef enum Stat
{
	status_ok,
	status_denied,
	status_rpc,
	status_param,
	status_other
} Stat;

extern Stat table_lookup(/* char *target; Uid *key; Appt **r */);

extern Stat table_lookup_next_larger(/* char *target; Uid *key; Appt **r */);

extern Stat table_lookup_next_smaller(/* char *target; Uid *key; Appt **r */);

extern Stat table_lookup_range(/* char *target; Range *range; Appt **r */);

extern Stat table_insert(/* char *target; Appt *a; Appt **r */);

extern Stat table_delete(/* char *target; Uid *key; Appt **r */);

extern Stat table_change(/* char *target; Id *key; Appt *a; Appt **r */);

extern Stat table_delete_instance(/* char *target; Uid *key; Appt **r */);

extern Stat table_change_instance(/* char *target; Id *key; Appt *a; Appt **r */);

extern Stat table_lookup_next_reminder(/* char *target; long key; Reminder **r */);

extern Table_Status table_check(/* char *target */);

extern int table_size(/* char *target */);

extern Stat table_abbrev_lookup_range(/* char *target; Range *range; Abb_Appt **r */);

extern Stat table_abbrev_lookup_key_range(/* char *target; Keyrange *krange; Abb_Appt **r */);

extern Stat table_get_access(/* char *target; Access_Entry **accesslist */);

extern Stat table_set_access(/* char *target; Access_Entry *accesslist */);

extern char *table_get_credentials();

extern long table_gmtoff(/* char *host */);

extern u_long table_version(/* char *target; */);

extern int table_abbrev_get_cache_size();

extern void table_abbrev_set_cache_size(/* int */);

/********************  Private Types & Procs ********************/
typedef enum Transport_type
{
        tcp_transport,
        udp_transport
} Transport_type;

typedef struct cl_info {
	caddr_t	cl;
	Transport_type type;
	u_long	vers_out;
	char	*host;
	long	last_used;
	struct cl_info *next;
} Client_Info;

extern Client_Info * table_create_client(/* char *host; int timeout */);
