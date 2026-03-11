# Makefile for clientidtool methods
#
#ident   "@(#)Makefile 1.24 92/06/15 SMI"
#
SHELL	= /bin/sh
CLASS	= install

# passed in from upper level makefile for -g or -O optimization 
OPTFLAG= -g 
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

LIBOBJS	= path_type.o softinfo_scan.o fw_interface.o field_parse.o \
	store_string.o wildcard.o

I18NLIB	= -lintl

LIB	= inst_method.a
FWLIBS	= -ladmapm -ladmcom -ladmagt -ladmsec -lrpcsvc $(I18NLIB)

TLIBS	= tfw_interface.o $(LIB) 

CFLAGS	= $(OPTFLAG)

LDFLAGS = ${OPTFLAG}

PROGS =		create_root \
		get_os_pathnames \
		get_usr_pathnames \
		get_root_pkg_size \
		list_supported_archs

TPROGS = ${PROGS:%=t%}

LINTPROGS = ${PROGS:%=%-lint}
RUNLINT	= lint -u -x -I$(COMMINCL)

CFILES =	create_root.c \
		field_parse.c \
		fw_interface.c \
		get_os_pathnames.c \
		get_root_pkg_size.c \
		get_usr_pathnames.c \
		list_supported_archs.c \
		path_type.c \
		softinfo_scan.c \
		store_string.c \
		wildcard.c 

HFILES =	cd_pathnames.h \
		cl_install_errs.h \
		cl_install_parms.h \
		field_parse.h \
		fw_interface.h \
		infofile.h \
		path_type.h \
		softinfo_scan.h \
		store_string.h \
		wildcard.h

ETCFILES =	Makefile \
		proto-acl \
		proto-auth \
		proto-id

all:	$(PROGS) messages

clean:
	-rm -f core errs tags *.o *.BAK $(PROGS) $(TPROGS) $(LIB) *.po *.mo

strip::
	for i in ${PROGS}; do \
		strip $$i; \
		mcs -d $$i; \
		mcs -a ${MCSSTRING} $$i; \
	done

create_root:	create_root.o $(LIB)
	$(CC) -o $@ ${LDFLAGS} create_root.o $(LIB) $(FWLIBS)

get_os_pathnames:	get_os_pathnames.o $(LIB)
	$(CC) -o $@ ${LDFLAGS} get_os_pathnames.o $(LIB) $(FWLIBS)

get_usr_pathnames:	get_usr_pathnames.o $(LIB)
	$(CC) -o $@ ${LDFLAGS} get_usr_pathnames.o $(LIB) $(FWLIBS)

get_root_pkg_size:	get_root_pkg_size.o $(LIB)
	$(CC) -o $@ ${LDFLAGS} get_root_pkg_size.o $(LIB) $(FWLIBS)

list_supported_archs:	list_supported_archs.o $(LIB)
	$(CC) -o $@ ${LDFLAGS} list_supported_archs.o $(LIB) $(FWLIBS)

# test-all builds versions of the methods that do not use the framework. They
# link up with an interface file that picks parameters off the command line,
# and any output calls to the framework are replaced by printfs. The list
# of test programs is the list of programs with a "t" prepended to each name

test-all:	$(TPROGS) messages_test

tcreate_root:	create_root.o $(TLIBS)
	$(CC) -o $@ create_root.o $(TLIBS) $(I18NLIB)

tget_os_pathnames:	get_os_pathnames.o $(TLIBS)
	$(CC) -o $@ get_os_pathnames.o $(TLIBS) $(I18NLIB)

tget_usr_pathnames:	get_usr_pathnames.o $(TLIBS)
	$(CC) -o $@ get_usr_pathnames.o $(TLIBS) $(I18NLIB)

tget_root_pkg_size:	get_root_pkg_size.o $(TLIBS)
	$(CC) -o $@ get_root_pkg_size.o $(TLIBS) $(I18NLIB)

tlist_supported_archs:	list_supported_archs.o $(TLIBS)
	$(CC) -o $@ list_supported_archs.o $(TLIBS) $(I18NLIB)

tget_disk_props:	get_disk_props.o $(TLIBS)
	$(CC) -o $@ get_disk_props.o $(TLIBS) $(I18NLIB)

tset_disk_props:	set_disk_props.o $(TLIBS)
	$(CC) -o $@ set_disk_props.o $(TLIBS) $(I18NLIB)

$(LIB):		$(LIBOBJS)
	ar r $(LIB) $?

tfw_interface.o:	fw_interface.c fw_interface.h
	rm -f tfw_interface.c
	ln -s fw_interface.c tfw_interface.c
	$(CC) -c $(CFLAGS) -DFW_DEBUG tfw_interface.c
	rm -f tfw_interface.c

fw_interface.o:		fw_interface.c fw_interface.h
	$(CC) -c $(CFLAGS) fw_interface.c


# Create a message file for domain "install_msgs".
messages: $(CFILES) $(HFILES)
	@echo "Creating message file for domain install_msgs"
	@grep 'gettext' $(HFILES) | sed 's/#//' > tmp.c
	@xgettext -s -d "install_msgs" $? tmp.c
	@rm -f tmp.c

# Create a message file with "translated" test strings.
# Turn the po file into an mo file ready for testing.
messages_test: $(CFILES) $(HFILES)
	@echo "Creating test message file for domain install_msgs"
	@grep 'gettext' $(HFILES) | sed 's/#//' > tmp.c
	@xgettext -s -d "install_msgs" -mдтс $? tmp.c
	@msgfmt install_msgs.po
	@rm -f tmp.c

# Support for framework security files
ACLPROGS = ${PROGS:%=%.acl}

acl:	$(ACLPROGS)

$(ACLPROGS):	proto-acl proto-auth proto-id
	admsec setacl -c $(CLASS) -m ${@:%.acl=%} `cat proto-acl`
	admsec setauth -c $(CLASS) -m ${@:%.acl=%} `cat proto-auth`
	admsec setid -c $(CLASS) -m ${@:%.acl=%} `cat proto-id`
	@echo ' '
 
# Support for getting copies of source and binaries
list-bin:
	@ls $(PROGS)

list-tbin:
	@ls $(TPROGS)

list-src:
	@ls $(HFILES) $(CFILES) $(ETCFILES)

# Support for running lint
lint-all:	$(PROGS) $(LINTPROGS)

create_root-lint:
	@echo ===== Lint output for create_root =====
	$(RUNLINT) create_root.c fw_interface.c field_parse.c path_type.c \
		softinfo_scan.c store_string.c wildcard.c 2>&1
	@echo ===== End of lint output =====

get_os_pathnames-lint:
	@echo ===== Lint output for get_os_pathnames =====
	$(RUNLINT) get_os_pathnames.c fw_interface.c path_type.c \
		store_string.c 2>&1
	@echo ===== End of lint output =====

get_root_pkg_size-lint:
	@echo ===== Lint output for get_root_pkg_size =====
	$(RUNLINT) get_root_pkg_size.c field_parse.c fw_interface.c \
		softinfo_scan.c store_string.c wildcard.c 2>&1
	@echo ===== End of lint output =====

get_usr_pathnames-lint:
	@echo ===== Lint output for get_usr_pathnames =====
	$(RUNLINT) get_usr_pathnames.c field_parse.c fw_interface.c \
		path_type.c softinfo_scan.c store_string.c wildcard.c 2>&1
	@echo ===== End of lint output =====

list_supported_archs-lint:
	@echo ===== Lint output for list_supported_archs =====
	$(RUNLINT) list_supported_archs.c field_parse.c fw_interface.c \
		path_type.c softinfo_scan.c store_string.c wildcard.c 2>&1
	@echo ===== End of lint output =====


# FORCE target - always out of date
FORCE:


# Self dependencies
create_root.o:		create_root.c cl_install_parms.h
get_os_pathnames.o:	get_os_pathnames.c cl_install_parms.h
get_root_pkg_size.o:	get_root_pkg_size.c cl_install_parms.h
get_usr_pathnames.o:	get_usr_pathnames.c cl_install_parms.h
list_supported_archs.o:	list_supported_archs.c cl_install_parms.h

field_parse.o:		field_parse.c field_parse.h
path_type.o:		path_type.c path_type.h
softinfo_scan.o:	softinfo_scan.c softinfo_scan.h
store_string.o:		store_string.c store_string.h
wildcard.o:		wildcard.c wildcard.h

# Cross dependencies
create_root.o:		field_parse.h
create_root.o:		fw_interface.h
create_root.o:		infofile.h
create_root.o:		path_type.h
create_root.o:		softinfo_scan.h
create_root.o:		store_string.h
fw_interface.o:		cl_install_errs.h
get_os_pathnames.o:	cd_pathnames.h
get_os_pathnames.o:	field_parse.h
get_os_pathnames.o:	fw_interface.h
get_os_pathnames.o:	path_type.h
get_os_pathnames.o:	store_string.h
get_root_pkg_size.o:	field_parse.h
get_root_pkg_size.o:	fw_interface.h
get_root_pkg_size.o:	infofile.h
get_root_pkg_size.o:	path_type.h
get_root_pkg_size.o:	softinfo_scan.h
get_root_pkg_size.o:	store_string.h
get_usr_pathnames.o:	field_parse.h
get_usr_pathnames.o:	fw_interface.h
get_usr_pathnames.o:	infofile.h
get_usr_pathnames.o:	path_type.h
get_usr_pathnames.o:	softinfo_scan.h
get_usr_pathnames.o:	store_string.h
list_supported_archs.o:	field_parse.h
list_supported_archs.o:	fw_interface.h
list_supported_archs.o:	infofile.h
list_supported_archs.o:	path_type.h
list_supported_archs.o:	softinfo_scan.h
list_supported_archs.o:	store_string.h
softinfo_scan.o:	field_parse.h
softinfo_scan.o:	infofile.h
softinfo_scan.o:	wildcard.h
tfw_interface.o:	cl_install_errs.h
