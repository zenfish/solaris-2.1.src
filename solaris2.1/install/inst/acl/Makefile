#
# Makefile to make acl stuff for our methods
# @(#)Makefile 1.2 92/03/02
#
TEMPLATEDIR:sh=pwd
TEMPLATE_FILES = template_default template_display template_read \
	template_write template_read_root template_write_root

all: check acl.object acl.install

strip:

acl.object: ${TEMPLATE_FILES} Makefile
	@-mkdir classes
	@-mkdir classes/object
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c object -m template_default -f ${TEMPLATEDIR}/template_default
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c object -m template_write -f ${TEMPLATEDIR}/template_write
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c object -m template_read_root -f ${TEMPLATEDIR}/template_read_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c object -m template_write_root -f ${TEMPLATEDIR}/template_write_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c object -d -use -c object -m template_default
	touch acl.object

acl.install: acl.object Makefile
	@-mkdir classes
	@-mkdir classes/install
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c install \
		-m list_supported_archs \
		-use -c object -m template_read_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c install \
		-m get_os_pathnames \
		-use -c object -m template_read_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c install \
		-m get_usr_pathnames \
		-use -c object -m template_read_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c install \
		-m get_root_pkg_size \
		-use -c object -m template_read_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c install \
		-m create_root \
		-use -c object -m template_write_root
	ADMINPATH=`pwd`;export ADMINPATH;/usr/sbin/admsec set -c install -d \
		-use -c object -m template_default

check:
	@echo "check sysadm::14: entry in /etc/group"
	@egrep -s "sysadm::14:" /etc/group
	@if [ ! -x /usr/sbin/admsec ] ; then \
		echo "can't execute /usr/sbin/admsec" ; \
		exit 1 ; \
	fi

clean:
	-rm -rf classes
	-rm acl.object
	-rm acl.install
