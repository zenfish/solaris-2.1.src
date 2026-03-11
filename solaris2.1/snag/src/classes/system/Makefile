#
# @(#)Makefile 1.99 92/09/08 SMI
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

# Define the class name
CLASS	= 	system
ACL	=	.acl
ACLLOCK =	$(ACL)lock
MKMSGS	=	../../cmd/mkmsgs/mkmsgs
MSGMASTER =	msg_master
MSG	=	system_msgs
TEXTDOMAIN =	$(MSG)
MSGOBJ	=	pics/$(MSG).o
MSGLIB	=	lib$(MSG).so.1
MSGPO	=	$(TEXTDOMAIN).po

# Define the subdirectories
# SUBDIRS= tty_ui

all:=           TARGET= all
install:=       TARGET= install
install_h:=     TARGET= install_h
install_meth:=	TARGET=	install_meth
install_lib:=	TARGET=	install_lib
install_disp:=	TARGET=	install_disp
clean:=         TARGET= clean
clobber:=       TARGET= clobber
lint:=          TARGET= lint

# Define the C-program method names as target variables (one per method)
GET_NET_IF_NAMES =	get_net_if_names
GET_NET_IF_IP_ADDR = 	get_net_if_ip_addr
SET_NET_IF_IP_ADDR =	set_net_if_ip_addr
GET_NET_IF_IP_NETMASK=	get_net_if_ip_netmask
SET_NET_IF_IP_NETMASK=	set_net_if_ip_netmask
GET_BEST_NET_IF =	get_best_net_if
SET_DEFAULT_IP_ROUTE =	set_default_ip_route
GET_DEFAULT_IP_ROUTE =	get_default_ip_route
SET_NODENAME = 		set_nodename
GET_NODENAME =		get_nodename
SET_DOMAIN =		set_domain
GET_DOMAIN =		get_domain
GET_DATE =		get_date
SET_DATE =		set_date
SYNC_DATE =		sync_date
SET_TIMEZONE =		set_timezone
GET_TIMEZONE =		get_timezone
GET_NET_IF_ETHER_ADDR =	get_net_if_ether_addr
SET_LB_NTOA_ENTRY =	set_lb_ntoa_entry
GET_RMINSTALL_MOUNTPTS = get_rminstall_mountpts
GET_SYSINFO =		get_sysinfo
MOUNTFS =		mountfs
SHAREFS =		sharefs
UNSHAREFS =		unsharefs
SETUP_SERVER_INFO =	setup_server_info
CUSTOMIZE_CLIENT_ENV =	customize_client_env
CUSTOMIZE_4XCLIENT_ENV = customize_4xclient_env
CONFIG_SYSTEM =		config_system
UNCONFIG_SYSTEM =	unconfig_system
CHECK_SERVER_STATUS =	check_server_status
CREATE_CLIENT_ENV =	create_client_env
CREATE_INSTALL_CLIENT_ENV = create_install_client_env
ADDCLIENT =		addclient
ADD_REMOTEINSTALL_PRIVS =	add_remoteinstall_privs
SHOW_CLIENT_PROPS =	show_client_props
RMCLIENT =		rmclient
RM_CLIENT_ENV =		rm_client_env
RM_SERVER_INFO =	rm_server_info
SET_NET_IF_STATUS =	set_net_if_status
SHOW_MOUNTFS =		show_mountfs
REMOVE_LB_NTOA_ENTRY =	remove_lb_ntoa_entry
FIND_FILE_IN_PATH=	find_file_in_path
GET_COMMAND_REV=	get_command_rev
GET_ELF_LIBS=		get_elf_libs
GET_FILE_CHECKSUM=	get_file_checksum
GET_FILE_PERMISSIONS=	get_file_permissions
GET_FILE_TYPE=		get_file_type
GET_KERNEL_REV=		get_kernel_rev
GET_OPENWIN_REV =	get_openwin_rev
SET_RUN_LEVEL =		set_run_level
UNCONFIG_FILES =	unconfig_files
CONFIG_NSSWITCH =	config_nsswitch
LIST_PATCHES =		list_patches

# Define scripts used by this class.
RCTOOL =	display.t \
		add.t \
		delete.t \
		file_server.t \
		main.t \
		media_server.t \
		method_params.t \
		name_service.t \
		priv.t \
		tz_params.t \
		view.t \
		cd.t \
		find.t

# Define shared scripts this class refers to.  
RCUTIL = 	misc_util.t \
		window_util.t \
		help_msgs_util.t

#Define all scripts referenced by this class.
RC =		$(RCTOOL) $(RCUTIL)

# The display method for systems is written in TCL, as is the
# top-level admintool.  We let admintool really install it, so
# for systems we can just symlink to it.
ADMDISPLAY =	admintool.display
ADMDISPLAY_LINK = ../object/$(ADMDISPLAY)

ADMTELLABOUT = 	admintool.tellabout
ADMTELLABOUT_LINK = ../object/$(ADMTELLABOUT)

HELP =		$(CLASS).info $(CLASS).hh

# Methods that are links to other programs
NISINIT = nisinit
NISINIT_LINK = /usr/sbin/$(NISINIT)

# Define the shell script method names to be installed in the class
YP_INIT_ALIASES = yp_init_aliases
YP_INIT_BINDING = yp_init_binding

SCRIPTS =	$(YP_INIT_ALIASES) $(YP_INIT_BINDING)

# Define miscellaneous text files to be installed in the class
ICONS =		hostmgr.mask.icon  hostmgr.mono.icon  hostmgr32.mono.icon
SMALLICON =	.system.icon
TXTS =		$(RCTOOL) .info.text $(ICONS) $(SMALLICON)
TXTLINKS = 	$(RCUTIL)

# Define the object files for each C-program method to be built
GET_NET_IF_NAMES_OBJ=	get_net_if_names.o
GET_NET_IF_IP_ADDR_OBJ=	get_net_if_ip_addr.o
SET_NET_IF_IP_ADDR_OBJ=	set_net_if_ip_addr.o
GET_NET_IF_IP_NETMASK_OBJ= get_net_if_ip_netmask.o
SET_NET_IF_IP_NETMASK_OBJ= set_net_if_ip_netmask.o
GET_BEST_NET_IF_OBJ =	get_best_net_if.o
SET_DEFAULT_IP_ROUTE_OBJ = set_default_ip_route.o
GET_DEFAULT_IP_ROUTE_OBJ = get_default_ip_route.o
SET_NODENAME_OBJ =	set_nodename.o
GET_NODENAME_OBJ =	get_nodename.o
SET_DOMAIN_OBJ =	set_domain.o
GET_DOMAIN_OBJ =	get_domain.o
GET_DATE_OBJ =		get_date.o
SET_DATE_OBJ =		set_date.o
SYNC_DATE_OBJ =		sync_date.o
SET_TIMEZONE_OBJ =	set_timezone.o mklink.o mkdir_path.o
GET_TIMEZONE_OBJ =	get_timezone.o
GET_NET_IF_ETHER_ADDR_OBJ = get_net_if_ether_addr.o
SET_LB_NTOA_ENTRY_OBJ =	set_lb_ntoa_entry.o
GET_RMINSTALL_MOUNTPTS_OBJ = get_rminstall_mountpts.o
GET_SYSINFO_OBJ =	get_sysinfo.o
MOUNTFS_OBJ =		mountfs.o filesys.o daemons.o mkdir_path.o
SHAREFS_OBJ =		sharefs.o filesys.o daemons.o
UNSHAREFS_OBJ =		unsharefs.o filesys.o daemons.o
SETUP_SERVER_INFO_OBJ =	setup_server_info.o archstr.o filesys.o daemons.o
CUSTOMIZE_CLIENT_ENV_OBJ =	customize_client_env.o mkdir_path.o \
		archstr.o system_utils.o
CUSTOMIZE_4XCLIENT_ENV_OBJ =	customize_4xclient_env.o mkdir_path.o \
		archstr.o system_utils.o makedev.o
CONFIG_SYSTEM_OBJ =	config_system.o dbstr.o
UNCONFIG_SYSTEM_OBJ =	unconfig_system.o dbstr.o
CHECK_SERVER_STATUS_OBJ =	check_server_status.o daemons.o archstr.o
CREATE_CLIENT_ENV_OBJ =	create_client_env.o mkdir_path.o archstr.o mklink.o
CREATE_INSTALL_CLIENT_ENV_OBJ =	create_install_client_env.o \
		mkdir_path.o mklink.o archstr.o
ADDCLIENT_OBJ = 	addclient.o archstr.o dbstr.o update_bootparams.o
ADD_REMOTEINSTALL_PRIVS_OBJ = 	add_remoteinstall_privs.o archstr.o dbstr.o \
			update_bootparams.o
SHOW_CLIENT_PROPS_OBJ =	show_client_props.o dbstr.o
RMCLIENT_OBJ =	rmclient.o archstr.o dbstr.o
RM_CLIENT_ENV_OBJ =	rm_client_env.o
RM_SERVER_INFO_OBJ =	rm_server_info.o filesys.o daemons.o
SET_NET_IF_STATUS_OBJ =	set_net_if_status.o
SHOW_MOUNTFS_OBJ = show_mountfs.o
REMOVE_LB_NTOA_ENTRY_OBJ =	remove_lb_ntoa_entry.o
CONFIG_NSSWITCH_OBJ =	config_nsswitch.o
FIND_FILE_IN_PATH_OBJ =	$(FIND_FILE_IN_PATH).o 
GET_COMMAND_REV_OBJ =	$(GET_COMMAND_REV).o
GET_ELF_LIBS_OBJ =	$(GET_ELF_LIBS).o
GET_FILE_CHECKSUM_OBJ =	$(GET_FILE_CHECKSUM).o
GET_FILE_PERMISSIONS_OBJ =	$(GET_FILE_PERMISSIONS).o
GET_FILE_TYPE_OBJ =	$(GET_FILE_TYPE).o
GET_KERNEL_REV_OBJ =	$(GET_KERNEL_REV).o
GET_OPENWIN_REV_OBJ =	$(GET_OPENWIN_REV).o
SET_RUN_LEVEL_OBJ =	$(SET_RUN_LEVEL).o
UNCONFIG_FILES_OBJ =	$(UNCONFIG_FILES).o
LIST_PATCHES_OBJ = 	$(LIST_PATCHES).o

# Define the set of C-program methods to be made (list of method targets)
PROGS =		$(GET_NET_IF_NAMES) $(GET_NET_IF_IP_ADDR) \
		$(GET_NET_IF_IP_NETMASK) $(SET_NET_IF_IP_ADDR) \
		$(SET_NET_IF_IP_NETMASK) $(GET_BEST_NET_IF) \
		$(SET_DEFAULT_IP_ROUTE) \
		$(GET_DEFAULT_IP_ROUTE) $(SET_NODENAME) $(GET_NODENAME) \
		$(SET_DOMAIN) $(GET_DOMAIN) $(GET_DATE) $(SET_DATE) \
		$(SYNC_DATE)  \
		$(SET_TIMEZONE) $(GET_TIMEZONE) $(GET_NET_IF_ETHER_ADDR) \
		$(SET_LB_NTOA_ENTRY) $(GET_SYSINFO) $(MOUNTFS) $(SHAREFS) \
		$(UNSHAREFS) $(CHECK_SERVER_STATUS) \
		$(CREATE_CLIENT_ENV) $(CUSTOMIZE_CLIENT_ENV) \
		$(CUSTOMIZE_4XCLIENT_ENV) \
		$(SETUP_SERVER_INFO) \
		$(ADDCLIENT) $(ADD_REMOTEINSTALL_PRIVS) \
		$(CREATE_INSTALL_CLIENT_ENV) \
		$(SHOW_CLIENT_PROPS) \
		$(RMCLIENT) $(RM_CLIENT_ENV) $(RM_SERVER_INFO) \
		$(CONFIG_SYSTEM) $(UNCONFIG_SYSTEM) $(SET_NET_IF_STATUS) \
		$(SHOW_MOUNTFS) $(REMOVE_LB_NTOA_ENTRY) \
		$(FIND_FILE_IN_PATH) $(GET_COMMAND_REV) $(GET_ELF_LIBS) \
		$(GET_FILE_CHECKSUM) $(GET_FILE_PERMISSIONS) \
		$(GET_FILE_TYPE) $(GET_KERNEL_REV) $(GET_OPENWIN_REV) \
		$(SET_RUN_LEVEL) $(UNCONFIG_FILES) $(CONFIG_NSSWITCH) \
		$(LIST_PATCHES) $(GET_RMINSTALL_MOUNTPTS)

# Define the set of C-program object files created by this Makefile
OBJECTS =	$(GET_NET_IF_NAMES_OBJ) $(GET_NET_IF_IP_ADDR_OBJ) \
		$(GET_NET_IF_IP_NETMASK_OBJ) $(SET_NET_IF_IP_ADDR_OBJ) \
		$(SET_NET_IF_IP_NETMASK_OBJ) $(GET_BEST_NET_IF_OBJ) \
		$(SET_DEFAULT_IP_ROUTE_OBJ) \
		$(GET_DEFAULT_IP_ROUTE_OBJ) $(SET_NODENAME_OBJ) \
		$(GET_NODENAME_OBJ) $(SET_DOMAIN_OBJ) $(GET_DOMAIN_OBJ) \
		$(GET_DATE_OBJ) $(SET_DATE_OBJ) $(SYNC_DATE_OBJ) \
		$(SET_TIMEZONE_OBJ) $(GET_TIMEZONE_OBJ) \
		$(GET_NET_IF_ETHER_ADDR_OBJ) \
		$(SET_LB_NTOA_ENTRY_OBJ) $(GET_SYSINFO_OBJ) $(MOUNTFS_OBJ) \
		$(SHAREFS_OBJ) $(UNSHAREFS_OBJ) $(CHECK_SERVER_STATUS_OBJ) \
		$(CREATE_CLIENT_ENV_OBJ) $(CUSTOMIZE_CLIENT_ENV_OBJ) \
		$(CUSTOMIZE_4XCLIENT_ENV_OBJ) \
		$(SETUP_SERVER_INFO_OBJ) \
		$(ADDCLIENT_OBJ) $(ADD_REMOTEINSTALL_PRIVS_OBJ) \
		$(CREATE_INSTALL_CLIENT_ENV_OBJ) \
		$(SHOW_CLIENT_PROPS_OBJ) \
		$(RMCLIENT_OBJ) $(RM_CLIENT_ENV_OBJ) $(RM_SERVER_INFO_OBJ) \
		$(CONFIG_SYSTEM_OBJ) $(UNCONFIG_SYSTEM_OBJ) \
		$(SET_NET_IF_STATUS_OBJ) \
		$(SHOW_MOUNTFS_OBJ) $(REMOVE_LB_NTOA_ENTRY_OBJ) \
		$(FIND_FILE_IN_PATH_OBJ) $(GET_COMMAND_REV_OBJ) \
		$(GET_ELF_LIBS_OBJ) $(GET_FILE_CHECKSUM_OBJ) \
		$(GET_FILE_PERMISSIONS_OBJ) \
		$(GET_FILE_TYPE_OBJ) $(GET_KERNEL_REV_OBJ) \
		$(GET_OPENWIN_REV_OBJ) $(SET_RUN_LEVEL_OBJ) \
		$(UNCONFIG_FILES_OBJ) $(CONFIG_NSSWITCH_OBJ) \
		$(LIST_PATCHES_OBJ) $(GET_RMINSTALL_MOUNTPTS_OBJ)

# Define the set of C-program source files used by this Makefile
SRCS =		$(OBJECTS:.o=.c)

SRCMSGS =	$(MSG).c $(MSG).h $(MSGPO)

# Define the set of files to be cleaned up by this Makefile
CLOBBERFILES =	$(PROGS) $(ACLLOCK) *% $(SRCMSGS)

# Define the exported headers for this class
EXPHDRS =	cl_system_parms.h cl_system_errs.h

include ../Makefile.classes

# Following variables define where to find header files
LOCINC =	.
RELINC =	../database ../lib/libadmutil ../lib/libadmdb ../lib
GENINC =	
CPPFLAGS =	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(CPPFLAGS.master)

# link time search for private libraries first in local build tree to get 
# "latest" version, then in normal location to get "previous" version
LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc
LIBADMUTIL =	-L../lib -L$(ROOTADMINCLASSLIBDIR) -ladmutil -lsocket -lnsl -lgen
LIBSOCKET = 	-lsocket -lnsl
LIBELF =	-lelf
LIBINTL =	-lintl
LIBMSGS =	-L. -L$(ROOTADMINCLASSLIBDIR) -l$(MSG)
LIBRARIES =	$(MSGLIB)
ROOTADMINCLASSLIBS=	$(LIBRARIES:%=$(ROOTADMINCLASSLIBDIR)/%)

# conditional assignments
pics/%.o  :=	CPPFLAGS.master += -K PIC

# build rule for "portable" source
objs/%.o profs/%.o pics/%.o: %.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

# Definition of full path target definitions (based on Makefile.class)
ROOTUSRINCL =		$(ROOT)/usr/include/admin
ROOTUSRINCLEXP=		$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTADMINCLASSDIR =	$(ROOTADMINCLASS)/$(CLASS)
ROOTADMINCLASSPROGS =	$(PROGS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSSCRIPTS =	$(SCRIPTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTNISINIT =		$(ROOTADMINCLASSDIR)/$(NISINIT)
ROOTADMINCLASSLINKS =	$(ROOTNISINIT)
ROOTADMINCLASSTXTS =	$(TXTS:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTXTLINKS = $(TXTLINKS:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACL 	=	$(ACL:%=$(ROOTADMINCLASSDIR)/%)
ROOTCLASSACLLOCK =	$(ACLLOCK:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSDISPLAY =	$(ADMDISPLAY:%=$(ROOTADMINCLASSDIR)/%)
ROOTADMINCLASSTELLABOUT = $(ADMTELLABOUT:%=$(ROOTADMINCLASSDIR)/%)

ROOTADMINHELPDIR =	$(ROOTADMINCLASS)/locale/C/help
ROOTADMINHELPINFO =	$(HELP:%=$(ROOTADMINHELPDIR)/%)

# Following defines protections under which methods should be installed.
$(ROOTUSRINCLEXP) 	:=	FILEMODE = 644
$(ROOTADMINCLASSPROGS)	:=	FILEMODE = 0711
$(ROOTADMINCLASSSCRIPTS) :=	FILEMODE = 0755
$(ROOTADMINCLASSTXTS)	:=	FILEMODE = 0644
$(ROOTADMINHELPINFO)	:=	FILEMODE = 0644
$(ROOTCLASSACL)		:=	FILEMODE = 0644
$(ROOTCLASSACLLOCK)	:=	FILEMODE = 0644
$(ROOTADMINCLASSLIBS)   :=	FILEMODE = 0644

$(ROOTADMINCLASSDIR) :=	DIRMODE = 711
$(ROOTADMINCLASSLIBDIR)	:=	DIRMODE = 0711

# Conditional redefinition of objects based upon method
$(GET_NET_IF_NAMES)	:= OBJS = $(GET_NET_IF_NAMES_OBJ)
$(GET_NET_IF_IP_ADDR)	:= OBJS = $(GET_NET_IF_IP_ADDR_OBJ)
$(SET_NET_IF_IP_ADDR)	:= OBJS = $(SET_NET_IF_IP_ADDR_OBJ)
$(GET_NET_IF_IP_NETMASK) := OBJS = $(GET_NET_IF_IP_NETMASK_OBJ)
$(SET_NET_IF_IP_NETMASK) := OBJS = $(SET_NET_IF_IP_NETMASK_OBJ)
$(GET_BEST_NET_IF)	:= OBJS = $(GET_BEST_NET_IF_OBJ)
$(SET_DEFAULT_IP_ROUTE)	:= OBJS = $(SET_DEFAULT_IP_ROUTE_OBJ)
$(GET_DEFAULT_IP_ROUTE)	:= OBJS = $(GET_DEFAULT_IP_ROUTE_OBJ)
$(SET_NODENAME)		:= OBJS = $(SET_NODENAME_OBJ)
$(GET_NODENAME)		:= OBJS = $(GET_NODENAME_OBJ)
$(SET_DOMAIN)		:= OBJS = $(SET_DOMAIN_OBJ)
$(GET_DOMAIN)		:= OBJS = $(GET_DOMAIN_OBJ)
$(GET_DATE)		:= OBJS = $(GET_DATE_OBJ)
$(SET_DATE)		:= OBJS = $(SET_DATE_OBJ)
$(SYNC_DATE)		:= OBJS = $(SYNC_DATE_OBJ)
$(SET_TIMEZONE)		:= OBJS = $(SET_TIMEZONE_OBJ)
$(GET_TIMEZONE)		:= OBJS = $(GET_TIMEZONE_OBJ)
$(GET_NET_IF_ETHER_ADDR) := OBJS = $(GET_NET_IF_ETHER_ADDR_OBJ)
$(SET_LB_NTOA_ENTRY)	:= OBJS = $(SET_LB_NTOA_ENTRY_OBJ)
$(GET_RMINSTALL_MOUNTPTS) := OBJS = $(GET_RMINSTALL_MOUNTPTS_OBJ)
$(GET_SYSINFO)		:= OBJS = $(GET_SYSINFO_OBJ)
$(MOUNTFS)		:= OBJS = $(MOUNTFS_OBJ)
$(SHAREFS)		:= OBJS = $(SHAREFS_OBJ)
$(UNSHAREFS)		:= OBJS = $(UNSHAREFS_OBJ)
$(SETUP_SERVER_INFO)	:= OBJS = $(SETUP_SERVER_INFO_OBJ)
$(CUSTOMIZE_CLIENT_ENV)	:= OBJS = $(CUSTOMIZE_CLIENT_ENV_OBJ)
$(CUSTOMIZE_4XCLIENT_ENV) := OBJS = $(CUSTOMIZE_4XCLIENT_ENV_OBJ)
$(CONFIG_SYSTEM)	:= OBJS = $(CONFIG_SYSTEM_OBJ)
$(UNCONFIG_SYSTEM)	:= OBJS = $(UNCONFIG_SYSTEM_OBJ)
$(CHECK_SERVER_STATUS)	:= OBJS = $(CHECK_SERVER_STATUS_OBJ)
$(CREATE_CLIENT_ENV)	:= OBJS = $(CREATE_CLIENT_ENV_OBJ)
$(CREATE_INSTALL_CLIENT_ENV) := OBJS = $(CREATE_INSTALL_CLIENT_ENV_OBJ)
$(ADDCLIENT)		:= OBJS = $(ADDCLIENT_OBJ)
$(ADD_REMOTEINSTALL_PRIVS)	:= OBJS = $(ADD_REMOTEINSTALL_PRIVS_OBJ)
$(SHOW_CLIENT_PROPS)	:= OBJS = $(SHOW_CLIENT_PROPS_OBJ)
$(RMCLIENT)		:= OBJS = $(RMCLIENT_OBJ)
$(RM_CLIENT_ENV)	:= OBJS = $(RM_CLIENT_ENV_OBJ)
$(RM_SERVER_INFO)	:= OBJS = $(RM_SERVER_INFO_OBJ)
$(SET_NET_IF_STATUS)	:= OBJS = $(SET_NET_IF_STATUS_OBJ)
$(SHOW_MOUNTFS)		:= OBJS = $(SHOW_MOUNTFS_OBJ)
$(REMOVE_LB_NTOA_ENTRY)	:= OBJS = $(REMOVE_LB_NTOA_ENTRY_OBJ)
$(FIND_FILE_IN_PATH)	:= OBJS = $(FIND_FILE_IN_PATH_OBJ)
$(GET_COMMAND_REV)	:= OBJS = $(GET_COMMAND_REV_OBJ)
$(GET_ELF_LIBS)		:= OBJS = $(GET_ELF_LIBS_OBJ)
$(GET_FILE_CHECKSUM)	:= OBJS = $(GET_FILE_CHECKSUM_OBJ)
$(GET_FILE_PERMISSIONS)	:= OBJS = $(GET_FILE_PERMISSIONS_OBJ)
$(GET_FILE_TYPE)	:= OBJS = $(GET_FILE_TYPE_OBJ)
$(GET_KERNEL_REV)	:= OBJS = $(GET_KERNEL_REV_OBJ)
$(GET_OPENWIN_REV)	:= OBJS = $(GET_OPENWIN_REV_OBJ)
$(SET_RUN_LEVEL)	:= OBJS = $(SET_RUN_LEVEL_OBJ)
$(UNCONFIG_FILES)	:= OBJS = $(UNCONFIG_FILES_OBJ)
$(CONFIG_NSSWITCH)	:= OBJS = $(CONFIG_NSSWITCH_OBJ)
$(LIST_PATCHES)		:= OBJS = $(LIST_PATCHES_OBJ)

# Conditional redefinition of libraries based upon method
$(GET_NET_IF_NAMES)	:= LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(GET_NET_IF_IP_ADDR)	:= LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(SET_NET_IF_IP_ADDR)	:= LIBS =  $(LIBADMAPM) $(LIBADMUTIL)
$(GET_NET_IF_IP_NETMASK) := LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(SET_NET_IF_IP_NETMASK) := LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_BEST_NET_IF)	:= LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(SET_DEFAULT_IP_ROUTE)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_DEFAULT_IP_ROUTE) := LIBS = $(LIBADMAPM) $(LIBADMUTIL) $(LIBELF)
$(SET_NODENAME)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_NODENAME)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(SET_DOMAIN)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_DOMAIN)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_DATE)		:= LIBS	= $(LIBADMAPM)
$(SET_DATE)		:= LIBS	= $(LIBADMAPM)
$(SYNC_DATE)		:= LIBS	= $(LIBADMAPM)
$(SET_TIMEZONE)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_TIMEZONE)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_NET_IF_ETHER_ADDR) := LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(SET_LB_NTOA_ENTRY)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_RMINSTALL_MOUNTPTS) := LIBS = $(LIBADMAPM)
$(GET_SYSINFO)		:= LIBS = $(LIBADMAPM)
$(MOUNTFS)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(SHAREFS)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(UNSHAREFS)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(SETUP_SERVER_INFO)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(CUSTOMIZE_CLIENT_ENV)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(CUSTOMIZE_4XCLIENT_ENV)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(CONFIG_SYSTEM)	:= LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(UNCONFIG_SYSTEM)	:= LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(CHECK_SERVER_STATUS)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(CREATE_CLIENT_ENV)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(CREATE_INSTALL_CLIENT_ENV) := LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(ADDCLIENT)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(ADD_REMOTEINSTALL_PRIVS)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(SHOW_CLIENT_PROPS)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(RMCLIENT)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(RM_CLIENT_ENV)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(RM_SERVER_INFO)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(SET_NET_IF_STATUS)	:= LIBS = $(LIBADMAPM) $(LIBSOCKET)
$(SHOW_MOUNTFS)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(REMOVE_LB_NTOA_ENTRY)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(FIND_FILE_IN_PATH)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_COMMAND_REV) 	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL) $(LIBELF)
$(GET_ELF_LIBS)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_FILE_CHECKSUM)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_FILE_PERMISSIONS) := LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_FILE_TYPE) 	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(GET_KERNEL_REV)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL) $(LIBELF)
$(GET_OPENWIN_REV)	:= LIBS = $(LIBADMAPM)
$(SET_RUN_LEVEL)	:= LIBS = $(LIBADMAPM)
$(UNCONFIG_FILES)	:= LIBS = $(LIBADMAPM)
$(CONFIG_NSSWITCH)	:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)
$(LIST_PATCHES)		:= LIBS = $(LIBADMAPM) $(LIBADMUTIL)

# Unconditional addition of LD_RUN_PATH to link of all methods to force
# run time search for libraries to pick up "standard" version even if
# LD_LIBRARY_PATH isn't set
$(PROGS)		:= LDFLAGS += -R$(ROOTADMINCLASSLIBDIR:$(ROOT)%=%)

# Installation of links and normal programs must be handled by different
# install rules.  These are covered by the following conditionals.
# $(ROOTADMINCLASSPROGS)	:= INS_RULE = $(INS.FILE)
# $(ROOTADMINCLASSSCRIPTS)	:= INS_RULE = $(INS.FILE)
# $(ROOTADMINCLASSTXTS)		:= INS_RULE = $(INS.FILE)
# $(ROOTCLASSACL)		:= INS_RULE = $(INS.FILE)
# $(ROOTCLASSACLLOCK)		:= INS_RULE = $(INS.FILE)
# $(ROOTNISINIT)	:= INS_RULE = -$(RM) $@; $(SYMLINK) $(NISINIT_LINK)  $@
$(ROOTNISINIT)	:= INS.file = $(RM) $(ROOTNISINIT); $(SYMLINK) $(NISINIT_LINK) $(ROOTNISINIT)
$(TXTLINKS)	:= INS.file = $(RM) $@; $(SYMLINK) ../object/$@ $@
$(ROOTADMINCLASSTXTLINKS)	:= INS.file = $(RM) $@; $(SYMLINK) ../object/$< $@

$(ROOTADMINCLASSDISPLAY)	:= INS.file = $(RM) $(ROOTADMINCLASSDISPLAY); $(SYMLINK) $(ADMDISPLAY_LINK) $(ROOTADMINCLASSDISPLAY)
$(ROOTADMINCLASSTELLABOUT)	:= INS.file = $(RM) $(ROOTADMINCLASSTELLABOUT); $(SYMLINK) $(ADMTELLABOUT_LINK) $(ROOTADMINCLASSTELLABOUT)

LDLIBS +=	$(LIBS) $(LIBINTL) $(LIBMSGS)

# No changes required below this line for adding new methods
.KEEP_STATE:

all: 		$(PROGS) $(ACLLOCK) $(TXTS) $(TXTLINKS) 
#		 $(SUBDIRS)

meth:		$(PROGS)

$(ACLLOCK):
		$(TOUCH) $@

FRC:

$(PROGS):	$$(OBJS) $(LIBRARIES)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

$(OBJECTS):	$(SRCMSGS)

$(MSGLIB):	pics $(MSGOBJ)
	$(LD) -G -z text -h $(MSGLIB) -o $@ $(MSGOBJ)
	BASENAME=`expr $@ : '\(.*\)\.'`; $(RM) $$BASENAME; $(SYMLINK) ./$@ $$BASENAME

objs profs pics libp:
	-@mkdir $@

# build xxx_message.o file for inclusion in links of individual methods
$(MSGOBJ):	$(SRCMSGS)

# build xxx_message.c and xxx_message.h files
$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
#	also build the xxx_message.po file that will be used as input to the
#	localization process -- not sure where to put it or how to distribute it
		$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)

# build the tool that processes msg files if it isn't built already
$(MKMSGS):	$(MKMSGS).c
		?$(CC) -o $(MKMSGS) $(MKMSGS).c

# include "install_h" as a dependency of next target if our interfaces are published
install:	all \
		install_meth \
		install_lib \
		install_disp \
		$(ROOTCLASSACL)	\
		$(ROOTCLASSACLLOCK) \
#		$(SUBDIRS)

install_h:	$(ROOTUSRINCLEXP) 
#		$(SUBDIRS)

install_meth:	$(ROOTADMINCLASSDIR) $(ROOTADMINCLASSPROGS) \
		$(ROOTADMINCLASSSCRIPTS) $(ROOTADMINCLASSLINKS)

install_lib:	$(ROOTADMINCLASSLIBDIR) $(ROOTADMINCLASSLIBS)

install_disp:	$(ROOTADMINCLASSTXTS)	$(ROOTADMINCLASSTXTLINKS) \
		$(ROOTADMINCLASSDISPLAY) $(ROOTADMINCLASSTELLABOUT) \
		$(ROOTADMINHELPINFO)

$(ROOTUSRINCL)/%: %
	$(INS.file)

$(ROOTADMINCLASS)/$(CLASS)/%: %
	$(INS.file)

$(ROOTADMINCLASSDIR):
	$(INS.dir)

$(ROOTADMINCLASSLIBDIR):
	$(INS.dir)

$(ROOTADMINCLASSLIBDIR)/%: %
	$(INS.file)
	BASENAME=`expr $@ : '\(.*\)\.'`; $(RM) $$BASENAME; $(SYMLINK) ./$< $$BASENAME

$(ROOTADMINHELPDIR)/%: %
	$(INS.file)

$(NISINIT): FRC

$(ADMDISPLAY): FRC

$(ADMTELLABOUT): FRC

$(TXTLINKS):
	$(INS.file)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS) $(MSGOBJ) $(LIBRARIES)

include ../Makefile.targ

# $(SUBDIRS): FRC
#	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
