#
#ident	"@(#)method_params.t	1.7	92/10/13 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# These are names of parameters (P_), methods (M_), values (V_) and
# class (C_) used to communicate with a method.  They correspond to the
# respective _PAR, _MTHD, & _VAL_ symbols that are found in method
# header files.
# 
# DO NOT CHANGE THESE UNLESS YOU KNOW WHAT YOU'RE DOING!  There is no
# way (yet) to derive these automatically from the header files
# themselves.
set C_CLASS			{printer}
set M_LIST_PRINTERS		{list_printers}
set M_LIST_NIS_PRINTERS		{list_nis_printers}
set M_VIEW_PRINTER		{view_printer}
set M_MODIFY_PRINTER		{modify_printer}
set M_ADD_PRINTER		{setup_print_server}
set M_ADD_CLIENT		{setup_print_client}
set M_REMOVE_PRINTER		{remove_printer}
set M_LIST_PORTS		{list_devices}
set M_GET_DEF_PRT		{get_default_printer}
set P_PRINTERNAME		{printer_name}
set P_PRINTERHOST		{printer_host}
set P_PRINTERCLIENT		{printer_client}
set P_PORT			{port}
set P_COMMENT			{description}
set P_PRINTER_TYPE		{printer_type}
set P_FILE_CONTENTS		{file_contents}
set P_DEFAULT_PRINTER		{default_printer}
set P_BANNER			{banner}
set P_ALLOW_USERS		{allow_users}
set P_FAULT_NOTIFY		{fault_notification}
set P_BSD_SERVER		{bsd_server}
set P_NS_SCOPE			{register_with_nisplus}
set P_ALT_PORTS			{alternate_ports}
set P_DEF_PRT_NAME		{default_printer_name}
set P_ENABLE_QUEUE		{enable_printer}
set P_ACCEPT_JOBS		{accept_requests}

set P_DOMAIN			{domain}
set P_NAMESERVICE		{nameservice}

set V_NISPLUS			{nis_plus}
set V_NIS			{nis}
set V_UFS			{ufs}
set V_UNKNOWN			{Unknown}
set V_UNDETERMINED		{NotDetermined}
set V_NOT_APPLICABLE		{not_applicable}
set V_DEFAULT_PRT		{default_printer}
set V_NODEFAULT_PRT		{not_default_printer}
set V_BSD_PRT_SERVER		{is_bsd_server}
set V_NONBSD_PRT_SERVER		{not_bsd_server}
set V_BANNER_ALWAYS		{always}
set V_BANNER_USER		{not_required}
set V_PS			{postscript}
set V_SIMPLE			{simple}
set V_BOTH			[concat $V_PS,$V_SIMPLE]
set V_NONE			{""}
set V_ANY			{any}
set V_FAULT_WRITE		{write}
set V_FAULT_MAIL		{mail}
set V_FAULT_NONE		{none}
set V_PTYPE_PS			{PS}
set V_PTYPE_PSR			{PSR}
set V_PTYPE_NEWSPRINT		{NeWSprint}
set V_PTYPE_EP2500		{epson2500}
set V_PTYPE_IBM			{ibmproprinter}
set V_PTYPE_QUME		{qume5}
set V_PTYPE_DAISY		{daisy}
set V_PTYPE_DIABLO		{diablo}
set V_PTYPE_DATAGRAPHIX		{datagraphix}
set V_PTYPE_DECLA100		{la100}
set V_PTYPE_DECLN03		{ln03}
set V_PTYPE_DECWRITER		{decwriter}
set V_PTYPE_TI			{ti800}
set V_NS_SCOPE_YES		{do_register}
set V_NS_SCOPE_NO		{do_not_register}
set V_ENABLE_QUEUE_YES		{do_enable}
set V_ENABLE_QUEUE_NO		{disable}
set V_ACCEPT_JOBS_YES		{do_accept}
set V_ACCEPT_JOBS_NO		{reject}

set method_externs \
{global	C_CLASS 		\
	\
	M_LIST_PRINTERS		M_VIEW_PRINTER \
	M_LIST_NIS_PRINTERS \
	M_ADD_PRINTER		M_REMOVE_PRINTER \
	M_LIST_PORTS		M_MODIFY_PRINTER \
	M_ADD_CLIENT		M_GET_DEF_PRT \
	\
	P_PRINTERHOST		P_DOMAIN \
	P_NAMESERVICE		P_NS_SCOPE \
	P_COMMENT 		P_PRINTERNAME \
	P_PRINTERCLIENT		P_PORT \
	P_PRINTER_TYPE		P_FILE_CONTENTS \
	P_DEFAULT_PRINTER	P_BANNER \
	P_ALLOW_USERS		P_BSD_SERVER \
	P_FAULT_NOTIFY		P_ALT_PORTS \
	P_DEF_PRT_NAME \
	P_ENABLE_QUEUE		P_ACCEPT_JOBS \
	\
	V_NISPLUS		V_NIS \
	V_UFS			V_UNKNOWN \
	V_DEFAULT_PRT		V_NODEFAULT_PRT \
	V_BANNER_ALWAYS		V_BANNER_USER \
	V_POSTSCRIPT		V_PS \
	V_ANY \
	V_BOTH			V_NONE \
	V_SIMPLE		V_FAULT_WRITE \
	V_FAULT_MAIL		V_FAULT_NONE \
	V_NONBSD_PRT_SERVER	V_BSD_PRT_SERVER \
	V_PTYPE_PS		V_UNDETERMINED \
	V_NOT_APPLICABLE	V_NS_SCOPE_YES \
	V_NS_SCOPE_NO		\
	V_ENABLE_QUEUE_YES	V_ENABLE_QUEUE_NO \
	V_ACCEPT_JOBS_YES	V_ACCEPT_JOBS_NO \
}
