/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)cl_printer_parms.h 1.8 92/10/13 SMI"

#ifndef _cl_printer_parms_h
#define _cl_printer_parms_h

/*
 * The name of this class is:
 */
#define PRT_CLASS	"printer"
#define CL_PRINTER	PRINTER_CLASS

/*
 * the methods for this class are:
 */
#define PRT_SETUP_PRINT_CLIENT_MTHD	"setup_print_client"
#define	PRT_DO_LPSYSTEM_MTHD		"do_lpsystem"
#define PRT_REMOVE_PRINTER_MTHD		"remove_printer"
#define PRT_SETUP_LOCAL_PRINTER_MTHD	"setup_local_printer"
#define PRT_SETUP_PRINT_SERVER_MTHD	"setup_print_server"
#define PRT_CONFIGURE_BSD_PRINT_CLIENT_MTHD	"configure_bsd_print_client"
#define PRT_CONFIGURE_S5_PRINT_CLIENT_MTHD	"configure_s5_print_client"
#define PRT_UNCONFIGURE_PRINTER_MTHD	"unconfigure_printer"
#define	PRT_VIEW_PRINTER_MTHD		"view_printer"
#define	PRT_LIST_PRINTERS_MTHD		"list_printers"
#define	PRT_LIST_NIS_PRINTERS_MTHD	"list_nis_printers"
#define	PRT_LIST_DEVICES_MTHD		"list_devices"
#define	PRT_MODIFY_PRINTER_MTHD		"modify_printer"
#define	PRT_MODIFY_LOCAL_PRINTER_MTHD	"modify_local_printer"
#define	PRT_MODIFY_PRINT_CLIENT_MTHD	"modify_print_client"
#define	PRT_GET_DEFAULT_PRINTER_MTHD	"get_default_printer"


/*
 * The following string defines represent the names of the input arguments
 * for this method:
 */

#define	PRT_RESTART_ATTEMPTS_PAR	"restart_attempts"
#define	PRT_PORT_PAR			"port"
#define	PRT_PRINTER_NAME_PAR		"printer_name"
#define	PRT_PRINTER_TYPE_PAR		"printer_type"
#define	PRT_FILE_CONTENTS_PAR		"file_contents"
#define	PRT_DESCRIPTION_PAR		"description"
#define	PRT_DEFAULT_PRINTER_PAR		"default_printer"
#define	PRT_PRINTER_HOST_PAR		"printer_host"
#define	PRT_TARGET_HOST_PAR		"target_host"
#define	PRT_PRINTER_CLIENT_PAR		"printer_client"
#define	PRT_BSD_SERVER_PAR		"bsd_server"
#define	PRT_BANNER_PAR			"banner"
#define	PRT_FAULT_NOTIFICATION_PAR	"fault_notification"
#define	PRT_ALLOW_USERS_PAR		"allow_users"
#define	PRT_DENY_USERS_PAR		"deny_users"
#define	PRT_REGISTER_WITH_NISPLUS_PAR	"register_with_nisplus"
#define	PRT_DOMAIN_PAR			"domain"
#define	PRT_LOCALLY_CONNECTED_PAR	"locally_connected"
#define	PRT_ALTERNATE_PORTS_PAR		"alternate_ports"
#define	PRT_DEFAULT_PRINTER_NAME_PAR	"default_printer_name"
#define PRT_ENABLE_PRINTER_PAR		"enable_printer"
#define PRT_ACCEPT_REQUESTS_PAR		"accept_requests"


/*
 * Some default values for certain parameters
 */

#define	PRT_DEF_RESTART_ATTEMPTS	"0"
#define	PRT_DEF_PRINTER_TYPE_PS		"PS"
#define	PRT_DEF_PRINTER_TYPE_PSR	"PSR"
#define PRT_DEF_PRINTER_TYPE_NEWSPRINT	"NeWSprint"
#define	PRT_DEF_PRINTER_TYPE_UNKNOWN	"unknown"
#define	PRT_DEF_FILE_CONTENTS_PS	"postscript"
#define	PRT_DEF_FILE_CONTENTS_SIMPLE	"simple"
#define	PRT_DEF_FILE_CONTENTS_BOTH	PRT_DEF_FILE_CONTENTS_PS","PRT_DEF_FILE_CONTENTS_SIMPLE
#define	PRT_DEF_FILE_CONTENTS_NONE	""
#define	PRT_DEF_FILE_CONTENTS_ANY	"any"
#define	PRT_DEF_PRINTER_NO		"not_default_printer"
#define	PRT_DEF_PRINTER_YES		"default_printer"
#define	PRT_DEF_BSD_SERVER_NO		"not_bsd_server"
#define	PRT_DEF_BSD_SERVER_YES		"is_bsd_server"
#define	PRT_DEF_BANNER_ALWAYS		"always"
#define	PRT_BANNER_NOT_REQUIRED		"not_required"
#define	PRT_FAULT_MAIL			"mail"
#define	PRT_FAULT_WRITE			"write"
#define	PRT_FAULT_NONE			"none"
#define	PRT_REGISTER_YES		"do_register"
#define	PRT_REGISTER_NO			"do_not_register"
#define	PRT_LOCALLY_CONNECTED_TRUE	"is_local"
#define	PRT_LOCALLY_CONNECTED_FALSE	"is_remote"
#define	PRT_DEFAULT_PRINTER_NAME_NONE	"None"
#define	PRT_ENABLE_PRINTER_YES		"do_enable"
#define	PRT_ENABLE_PRINTER_NO		"disable"
#define	PRT_ACCEPT_REQUESTS_YES		"do_accept"
#define	PRT_ACCEPT_REQUESTS_NO		"reject"


/*
 * If the parameter does not apply to this system
 * then indicate with this value:
 */
#define	PRT_PARM_NOT_APPLICABLE		"not_applicable"



#endif /* !_cl_printer_parms_h */
