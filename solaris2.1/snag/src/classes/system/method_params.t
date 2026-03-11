#
#ident	"@(#)method_params.t	1.5	92/08/13 SMI"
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
set C_CLASS			{system}
set DB_CLASS			{database}
set I_CLASS			{install}
set OBJ_CLASS			{object}
set M_COMMENT_DISPLAY		{comment.display}
set M_LIST_HOSTS		{list_hosts}
set M_SHOW_CLIENT_PROPS		{show_client_props}
set M_ADD_CLIENT		{addclient}
set M_ADD_PRIV			{add_remoteinstall_privs}
set M_REMOVE_CLIENT		{rmclient}
set M_LIST_SUPPORTED_ARCHS	{list_supported_archs}
set M_MOUNTFS			{mountfs}
set M_SHAREFS			{sharefs}
set M_GET_TIMEZONE		{get_timezone}
set P_CLIENTTYPE		{clienttype}
set P_IPADDR			{ip_addr}
set P_ETHERADDR			{ether_addr}
set P_HOSTNAME			{hostname}
set P_DOMAIN			{domain}
set P_NAMESERVICE		{nameservice}
set P_CPU_TYPE			{instruction_set}
set P_INST_ARCH			{inst_set_arch}
set P_ARCH_TYPE			{implementation_arch}
set P_IMP_ARCH			{imp_arch}
set P_TIMEZONE			{timezone}
set P_OS_NAME			{os_name}
set P_OS_PROD			{os_prod}
set P_OS_VERSION		{os_version}
set P_COREPATH			{dumppath}
set P_CORESIZE			{dumpsize}
set P_ROOTPATH			{rootpath}
set P_SWAPPATH			{swappath}
set P_EXECPATH			{execpath}
set P_KVMPATH			{kvmpath}
set P_RUN_HOST			{run_hostname}
set P_RUN_HIERARCHY		{run_hierarchy}
set P_SWAPSIZE			{swapsize}
set P_INSTALL_HOST		{install_hostname}
set P_INSTALL_HIERARCHY		{install_hierarchy}
set P_CDPATH			{cd_device}
set P_CLIENTDB_DEL		{clientdbdel}
set P_NOCONTACT			{remoteflag}
set P_DB_HOSTNAME		{db_hostname}
set P_CLIENTFLAG		{clientflag}
set P_DIRPATH			{dirpath}
set P_TERMTYPE			{term}
set P_OPTIONS			{options}
set P_DFSTYPE			{dfstype}
set P_FSTYPE			{fstype}
set P_FSCKDEV			{fsckdev}
set P_FSCKPASS			{fsckpass}
set P_RESOURCE			{resource}
set P_TAKEEFFECT		{takeeffect}
set P_MOUNTPT			{mountpt}
set P_PATHNAME			{pathname}
set P_DESCRIPTION		{description}
set P_CURR_TZ			{curr_tz}
set P_PERM_TZ			{perm_tz}

set V_SPARC			{sparc}
set V_INTEL			{intel}
set V_DISKLESS			{DISKLESS}
set V_DISKFULL			{DISKFULL}
set V_DATALESS			{DATALESS}
set V_NISPLUS			{nis_plus}
set V_NIS			{nis}
set V_UFS			{ufs}
set V_ALL			{all}
set V_CLIENTDB_REMOVE		{REMOVE}
set V_CLIENTDB_PRESERVE		{PRESERVE}
set V_UNKNOWN			{Unknown}
set V_INSTALL			{install}
set V_UNDETERMINED		{NotDetermined}
set V_NOT_APPLICABLE		{not_applicable}
set V_RO			{ro}
set V_ROANDANON			{ro,anon=0}
set V_HSFS			{hsfs}
set V_NFS			{nfs}
set V_NOWONLY			{nowonly}
set V_NOWANDBOOT		{nowandboot}
set V_DEF_MNT_OPT		{-}
set V_NO			{no}

set method_externs \
{global	C_CLASS		DB_CLASS	I_CLASS	OBJ_CLASS \
	\
	M_COMMENT_DISPLAY	M_LIST_HOSTS \
	M_SHOW_CLIENT_PROPS	M_ADD_CLIENT	M_REMOVE_CLIENT \
	M_LIST_SUPPORTED_ARCHS	M_MOUNTFS 	M_ADD_PRIV \
	M_SHAREFS		M_GET_TIMEZONE \
	P_CLIENTTYPE		P_IPADDR	P_ETHERADDR \
	P_HOSTNAME		P_DOMAIN	P_NAMESERVICE \
	P_CPU_TYPE		P_INST_ARCH	P_ARCH_TYPE \
	P_IMP_ARCH		P_TIMEZONE	P_OS_NAME \
	P_OS_PROD		P_OS_VERSION	P_COREPATH \
	P_CORESIZE		P_ROOTPATH	P_SWAPPATH \
	P_EXECPATH		P_KVMPATH	P_RUN_HOST \
	P_RUN_HIERARCHY		P_SWAPSIZE	P_INSTALL_HOST \
	P_INSTALL_HIERARCHY	P_CDPATH	P_CLIENTDB_DEL \
	P_NOCONTACT		P_DB_HOSTNAME	P_CLIENTFLAG \
	P_DIRPATH		P_TERMTYPE	P_OPTIONS \
	P_FSTYPE		P_FSCKDEV	P_RESOURCE \
	P_TAKEEFFECT		P_MOUNTPT 	P_DESCRIPTION \
	P_PATHNAME		P_FSCKPASS 	P_DFSTYPE \
	P_CURR_TZ		P_PERM_TZ \
	V_SPARC			V_INTEL		V_DISKLESS \
	V_DISKFULL		V_DATALESS	V_NISPLUS \
	V_NIS			V_UFS		V_ALL \
	V_CLIENTDB_REMOVE	V_UNKNOWN	V_CLIENTDB_PRESERVE \
	V_INSTALL		V_UNDETERMINED	V_RO \
	V_NOT_APPLICABLE \
	V_HSFS			V_NFS \
	V_NOWONLY		V_DEF_MNT_OPT \
	V_NO			V_NOWANDBOOT 	V_ROANDANON \
}
