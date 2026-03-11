/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.
 */

#ifndef _admsec_impl_h
#define	_admsec_impl_h

#pragma ident	"@(#)admsec_impl.h	1.9	92/01/30 SMI"

/*
 * FILE:  admsec_impl.h
 *
 *	Admin Framework security information command line interface
 *	syntax and internal define constants.
 */

/*
 * -----------------------------------------------------------------------
 * ADMSEC COMMAND SYNTAX DEFINE CONSTANTS
 * -----------------------------------------------------------------------
 */

/* Command return codes */
#define	RET_SUCCESS	0		/* Command succeeded */
#define	RET_FAIL	1		/* Command failed */
#define	RET_BAD		-1		/* Internal function failed */

/* Command line argument separator characters */
#define	STR_DELIMITER	'\0'		/* End of string argument */
#define	OPT_DELIMITER	'-'		/* Option prefix delimiter */
#define	ENT_DELIMITER	':'		/* Entry token type delimiter */
#define	TOK_DELIMITER	' '		/* Token delimiter */
#define	TOK_DELIMITER_STRING " "	/* Token delimiter string */

/* Command line major option definitions */
#define	CMD_SETACL	"setacl"	/* Set or reset ACL info */
#define	CMD_SAC		"sac"
#define	CMD_SETAUTH	"setauth"	/* Set or reset auth info */
#define	CMD_SAU		"sau"
#define	CMD_SETID	"setid"		/* Set or reset id info */
#define	CMD_SID		"sid"
#define	CMD_EDITACL	"editacl"	/* Edit ACL info */
#define	CMD_EDAC	"edac"
#define	CMD_LISTACL	"listacl"	/* List ACL info */
#define	CMD_LAC		"lac"
#define	CMD_LISTAUTH	"listauth"	/* List auth info */
#define	CMD_LAU		"lau"
#define	CMD_LISTID	"listid"	/* List id info */
#define	CMD_LID		"lid"

#define	CMD_SETALL	"set"		/* Set or reset all info */
#define	CMD_LISTALL	"list"		/* List all info */
#define	CMD_DELETE	"delete"	/* Delete all info */
#define	CMD_DEL		"del"

/* Command line class & method option definitions: first letter is unique */
#define	OPT_ALL		'a'		/* All entries */
#define	OPT_ALL_NAME	"all"
#define	OPT_CLASS	'c'		/* Class name */
#define	OPT_CLASS_NAME	"class"
#define	OPT_METHOD	'm'		/* Method name */
#define	OPT_METHOD_NAME	"method"
#define	OPT_DEFAULT	'd'		/* Class default */
#define	OPT_DEFAULT_NAME "default"
#define	OPT_VERSION	'v'		/* Class version */
#define	OPT_VERSION_NAME "version"

/* Command line source option definitions: First letter is unique */
#define	OPT_FILE	'f'		/* Info source is from a file */
#define	OPT_FILE_NAME	"file"
#define	OPT_USE		'u'		/* Info source is class or method */
#define	OPT_USE_NAME	"use"

/* Command line edit option definitions: First letter is unique */
#define	OPT_ADD		'a'		/* Edit ACL: add new ACL entries */
#define	OPT_ADD_NAME	"add"
#define	OPT_MODIFY	'm'		/* Edit ACL: modify ACL entries */
#define	OPT_MODIFY_NAME	"modify"
#define	OPT_REMOVE	'r'		/* Edit ACL: remove ACL entries */
#define	OPT_REMOVE_NAME	"remove"
#define	OPT_EXPUNGE	'x'		/* Edit ACL: clear ACL entries */
#define	OPT_EXPUNGE_NAME "xpunge"

/* Command line ACL flag option definitions */
#define	OPT_ONOFF	'o'		/* ACL on-off flag */
#define	OPT_ON_NAME	"on"		/* Set ACL on */
#define	OPT_OFF_NAME	"off"		/* Set ACL off */

/* Command line set identity option definitions */
#define	SID_SPECIAL	's'		/* Client or agent set identity */
#define	SID_CLIENT_NAME	"client"
#define	SID_AGENT_NAME	"agent"

/*
 * -----------------------------------------------------------------------
 * ADMSEC OUTPUT AND SOURCE FILE SYNTAX DEFINITIONS
 * -----------------------------------------------------------------------
 */

/* Security information comment line prefix definition */
#define	CMT_PREFIX		'#'
#define	CMT_PREFIX_STRING	"#"

/* Security information header definitions */
#define	HDR_HEADER		"Administration_Object"
#define	HDR_CLASS_NAME		"class="
#define	HDR_CLASS_NAME_SIZE	6
#define	HDR_VERSION_NAME	"version="
#define	HDR_VERSION_NAME_SIZE	8
#define	HDR_METHOD_NAME		"method="
#define	HDR_METHOD_NAME_SIZE	7
#define	HDR_CLASS_ENTRY_NAME	"*CLASS_ENTRY*"
#define	HDR_DEFAULT_ENTRY_NAME	"*DEFAULT_ENTRY*"

/* ACL definitions */
#define	ACL_HEADER		"ACL"
#define	ACL_FLAG_ON		"(ON)"
#define	ACL_FLAG_OFF		"(OFF)"

/* Authentication type and flavor prefix definitions */
#define	AUTH_HEADER		"Authentication"
#define	AUTH_TYPE_PREFIX	't'	/* Authentication type entry */
#define	AUTH_TYPE_NAME		"type"
#define	AUTH_TYPE_NAME_SIZE	4
#define	AUTH_FLAVOR_PREFIX	'f'	/* Authentication flavor entry */
#define	AUTH_FLAVOR_NAME	"flavor"
#define	AUTH_FLAVOR_NAME_SIZE	6

/* Set identity prefix definitions */
#define	SID_HEADER		"Set_Identity"
#define	SID_SPECIAL_PREFIX	's'	/* Client or agent set identity */
#define	SID_SPECIAL_NAME	"sid"
#define	SID_SPECIAL_NAME_SIZE	3
#define	SID_USER_PREFIX		'u'	/* User set identity */
#define	SID_USER_NAME		"user"
#define	SID_USER_NAME_SIZE	4
#define	SID_GROUP_PREFIX	'g'	/* Group set identity */
#define	SID_GROUP_NAME		"group"
#define	SID_GROUP_NAME_SIZE	5

/* Security information file token separators */
#define	SRC_SEPS		" \t\n"	/* Token separators */

/*
 * -----------------------------------------------------------------------
 * ADMSEC INTERNAL PROGRAM DEFINE CONSTANTS AND MACRO DEFINITIONS
 * -----------------------------------------------------------------------
 */

/* Iternationalization definitions */
#define	I18N_DOMAIN_DFLTNAME	"SYS_admsec"
#define	I18N_DOMAIN_PATHNAME	"/usr/lib/locale"
#define	I18N_DOMAIN_NAMESIZE	128

/* Internal command major option flag definitions */
#define	SETACL		1	/* Set or reset ACL info */
#define	SETAUTH		2	/* Set or reset authentication info */
#define	SETID		4	/* Set or reset identity info */
#define	EDITACL		8	/* Update ACL info */
#define	LISTACL		16	/* List ACL info */
#define	LISTAUTH	32	/* List authentication info */
#define	LISTID		64	/* List identity info */
#define	DELETEALL	128	/* Delete authentication info */

#define	SETALL		7	/* Set or reset all security info */
#define	LISTALL		112	/* List all security info */

/* Internal command line option flag definitions */
#define	METHOD_OPTION	0	/* Class method entry */
#define	CLASS_OPTION	1	/* Class entry itself */
#define	DEFAULT_OPTION	2	/* Class default entry */
#define	ALL_OPTION	4	/* Class entry itself */
#define	FILE_OPTION	8	/* Source is from a file */
#define	USE_OPTION	16	/* Source is from another class or method */

#define	CLASS_ENTRIES	3	/* Class entry types mask */

/* Internal command edit ACL option flag definitions */
#define	ADD_OPTION	1	/* Edit ACL: add new entries */
#define	MODIFY_OPTION	2	/* Edit ACL: modify entries */
#define	REMOVE_OPTION	4	/* Edit ACL: remove entries */
#define	EXPUNGE_OPTION	8	/* Edit ACL: expunge entries */
#define	OFF_OPTION	16	/* Edit ACL: set ACL flag off */
#define	ON_OPTION	32	/* Edit ACL: set ACL flag on */

#define	ACL_ENTRY_OPTIONS 7	/* Edit ACL: options requiring entries */

/* Internal buffer maximum sizes */
#define	ACL_MAXBUFFSIZE		4096	/* ACL entry buffer size */
#define	ERR_MAXBUFFSIZE		256	/* Error message buffer size */
#define	FILE_MAXNAMESIZE	256	/* Source file name buffer size */
#define	FILE_MAXLINESIZE	256	/* Source file name buffer size */
#define	AUTH_MAXTYPESIZE	32	/* Auth type name buffer size */
#define	AUTH_MAXFLAVORSIZE	256	/* Auth flavor names buffer size */

/* Internal macro definitions */
#define	STREQ(a, b)	(strcmp((a), (b)) == 0)
#define	STRNE(a, b)	(strcmp((a), (b)) != 0)

#endif	/* !_admsec_impl_h */
