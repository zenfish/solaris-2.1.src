#
# @(#)Makefile 1.31 92/07/27
#
# Makefile for 50install
#

#### config section ######

PACKAGEDIR=/pkgs
REDIR=/net/thor/pkg_staging/jupiter/bundled
DIRS= tools config hacks

MKDIRS=mnt tmp

########## rules ################

# "all" builds the subdirs/tools within this tree
all: ${DIRS} ${MKDIRS}

${DIRS}: FRC
	@echo "make $@"
	@cd $@; ${MAKE} ${MFLAGS}

${MKDIRS}:
	@-mkdir $@

#
# verify that the packages were copied over ok by running pkgchk
#
check::
	@cd ${PACKAGEDIR} ; \
	for i in SUNW* ; do \
		/usr/sbin/pkgchk -d ${PACKAGEDIR} $$i ; \
	done

#
# verify that the contents of the local packages are the same as the
# packages in RE by comparing each packages pkgmap file - if there are
# changes, names or checksums will be different
#
same::
	@-rm /tmp/s1 /tmp/s2 2> /dev/null
	@echo "Checking local packages..."
	@cd ${PACKAGEDIR} ; \
	for i in SUNW* ; do \
		if [ $$i != "SUNWcdrom" ]; then \
			echo $$i ; \
			diff $$i/pkgmap ${REDIR}/*/$$i/pkgmap ; \
		fi ; \
	done

packagetoc:: 
	@chmod +x dot.files/buildtoc
	@cd dot.files ; \
	./buildtoc -d ${PACKAGEDIR} -o order -t packagetoc

# step 1:
# proto builds the CDROM image prototype in UFS format
proto: all PROTO
	@date

PROTO:
	@rm -f PROTO
	@date
	@echo
	@VERSION=`cat RELEASE` && export VERSION && \
	PACKAGEDIR=${PACKAGEDIR} && export PACKAGEDIR && \
	DIST=`pwd` && export DIST && \
	echo "Run tools/makeproto" && \
	$${DIST}/tools/makeproto
	@date
	@DATE=`date` && echo "Proto done on: $${DATE}" > PROTO
	@echo "make proto successful"

bootparts::
	@echo "making bootparts"
	@-rm -rf bootparts
	@mkdir bootparts
	@disk=`grep '^4Disk[ 	]' config/disk | ( read d n j ; echo $$n ) ` ; \
	echo "disk is $${disk}" ; \
	cat config/partitions | \
	while read Part nopts type junk ; do \
		case $${Part} in \
		\#*|"") continue ;; \
		s0) continue ;; \
		s1) part=b ;; \
		s2) part=c ;; \
		s3) part=d ;; \
		s4) part=e ;; \
		s5) part=f ;; \
		s6) part=g ;; \
		s7) part=h ;; \
		esac ; \
		echo "dd if=$${disk}$${part} of=bootparts/$${Part} bs=8k" ; \
		dd if=$${disk}$${part} of=bootparts/$${Part} bs=8k > /dev/null ; \
	done
	@echo "done making bootparts"

# step 2:
# image creates the final CD image, ready to go onto a CDROM.
# the output is a file.  tools/makeimage uses Youngminds makedisc
# to RockRidge-ize slice 0.
#
image:
	@if [ ! -f PROTO ] ; then \
		echo "prototype disk image not made" ; \
		exit 1 ; \
	fi
	@if [ ! -f RELEASE ] ; then \
		echo "\"RELEASE\" file not present" ; \
		exit 1 ; \
	fi
	@if [ ! -d bootparts ] ; then \
		echo "bootparts directory not present" ; \
		exit 1 ; \
	fi
	@$(MAKE) rootid
	@VERSION=`cat RELEASE` && export VERSION && \
	DIST=`pwd` && export DIST && \
	DEST=`( cd .. ; pwd )`/image.$${VERSION} && \
	echo "run tools/makeimage"; \
	$${DIST}/tools/makeimage $${DEST}

# step 3:
# copy the image to the CDROM burner, and fire it off
# XXX manual for now


################## misc. targets ######################

consistent::
	@echo "Check system consistency"
	@if [ ! -f RELEASE ] ; then \
		echo "\"RELEASE\" file not present" ; \
		exit 1 ; \
	fi
	@$(MAKE) rootid
	@ls ${PACKAGEDIR} | egrep SUNW | sort > /tmp/s1
	@cat ./config/root_pkgs ./config/usr_pkgs | cut -f 1 | \
	cut -d ' ' -f 1 | egrep SUNW | sort >/tmp/s2
	@cmp -s /tmp/s1 /tmp/s2 || \
		(echo ; \
		echo "root_pkgs & usr_pkgs are inconsistent with delivered packages" ;\
		echo "delivered  config" ; \
		comm -3 /tmp/s1 /tmp/s2 )
	-diff ./files/bcheckrc ${PACKAGEDIR}/SUNWcsr/reloc/sbin/bcheckrc
	-diff ./files/inittab ${PACKAGEDIR}/SUNWcsr/reloc/etc/inittab
	-diff ./files/system ${PACKAGEDIR}/SUNWcsr/reloc/etc/system
	-diff ./rc2.d/S01MOUNTFSYS ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/MOUNTFSYS
	-diff ./rc2.d/S02PRESERVE ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/PRESERVE
	-diff ./rc2.d/S05RMTMPFILES ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/RMTMPFILES
	-diff ./rc2.d/S10disks ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/disks
	-diff ./rc2.d/S20sysetup ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/sysetup
	-diff ./rc2.d/S30sysid.net ${PACKAGEDIR}/SUNWadmr/reloc/etc/init.d/sysid.net
	-diff ./rc2.d/S69inet ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/inetinit
	-diff ./rc2.d/S71rpc ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/rpc
	-diff ./rc2.d/S71sysid.sys ${PACKAGEDIR}/SUNWadmr/reloc/etc/init.d/sysid.sys
	-diff ./rc2.d/S72inetsvc ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/inetsvc
	-diff ./rc2.d/S73nfs.client ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/nfs.client
	-diff ./rc2.d/S75cron ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/cron
	-diff ./rc2.d/S82mkdtab ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/mkdtab
	-diff ./rc2.d/S88sendmail ${PACKAGEDIR}/SUNWcsr/reloc/etc/init.d/sendmail
	-diff ./rc2.d/S91gsconfig ${PACKAGEDIR}/SUNWcg12/reloc/etc/init.d/gsconfig

# consistent with an installed system instead of delivered packages
syscon::
	echo "Check system consistency"
	-diff ./files/bcheckrc /sbin/bcheckrc
	-diff ./files/inittab /etc/inittab
	-diff ./files/system /etc/system
	-diff ./rc2.d/S01MOUNTFSYS /etc/init.d/MOUNTFSYS
	-diff ./rc2.d/S02PRESERVE /etc/init.d/PRESERVE
	-diff ./rc2.d/S05RMTMPFILES /etc/init.d/RMTMPFILES
	-diff ./rc2.d/S10disks /etc/init.d/disks
	-diff ./rc2.d/S20sysetup /etc/init.d/sysetup
	-diff ./rc2.d/S30sysid.net /etc/init.d/sysid.net
	-diff ./rc2.d/S69inet /etc/init.d/inetinit
	-diff ./rc2.d/S71rpc /etc/init.d/rpc
	-diff ./rc2.d/S71sysid.sys /etc/init.d/sysid.sys
	-diff ./rc2.d/S72inetsvc /etc/init.d/inetsvc
	-diff ./rc2.d/S73nfs.client /etc/init.d/nfs.client
	-diff ./rc2.d/S75cron /etc/init.d/cron
	-diff ./rc2.d/S82mkdtab /etc/init.d/mkdtab
	-diff ./rc2.d/S88sendmail /etc/init.d/sendmail
	-diff ./rc2.d/S91gsconfig /etc/init.d/gsconfig

cpio::
	@echo "Convert packages to cpio format"
	@cd ${PACKAGEDIR} ; \
	for i in SUNW* ; do \
		if [ "$$i" = "SUNWcdrom" ]; then \
			continue; \
		fi; \
		if [ -d "$$i" ]; then \
			echo "Processing: $$i"; \
			name=$$i/reloc; \
			bak=$$name".bak"; \
			if [ -d "$$name" ]; then \
				mv $$name $$bak; \
				here=`pwd`; \
				cd $$bak; \
				find . -depth -print | cpio -ocV -O $$here/$$name;\
				chmod 444 $$here/$$name; \
				cd $$here; \
			else \
				if [ -f "$$name" ]; then \
				    echo "Already Converted \"$$name\""; \
				fi \
			    fi \
		else \
			if [ -s "$$name" ]; then \
			    echo "<$$i> is not a directory"; \
			fi \
		fi; \
		if [ -f "$$name" -a  -d "$$bak" ]; then \
			/usr/bin/rm -rf $$bak; \
		fi \
	done

uncpio::
	@echo "Convert packages from cpio to directory format"
	@cd ${PACKAGEDIR} ; \
	for i in SUNW* ; do \
		if [ -d "$$i" ]; then \
			echo "Processing: $$i"; \
			name=$$i/reloc; \
			if [ -f $${name}.Z ]; then \
				uncompress $${name}.Z; \
			fi; \
			if [ -f "$$name" ]; then \
				mv $$name $$i/xx; \
				mkdir $$name; \
				here=`pwd`; \
				cd $$name; \
				cpio -idm < ../xx; \
				cd $$here; \
				rm -f $$i/xx; \
			fi; \
		fi; \
	done

compress::
	@echo "Compressing cpio format packages"
	@-cd ${PACKAGEDIR} ; \
	for i in SUNW* ; do \
		echo "Processing: $$i"; \
		for j in "/root" "/reloc"; do \
			name=$$i$$j; \
			if [ -f "$$name" ]; then \
				compress $$name; \
			else \
			    if [ -d "$$name" ]; then \
					echo "convert \"$$i\" to cpio and try again."; \
                fi \
			fi \
		done \
	done

rootid:
	@if [ "`/usr/ucb/whoami`x" != "root"x ] ; then \
		echo "You must make the CD image as \"root\"."; \
		false; \
	fi

FRC:

# XXX what about ../image.$${VERSION} ???
# XXX what about ../YoungMinds/*
clean:
	rm -f PROTO
	for i in ${DIRS}; do (cd $$i; ${MAKE} ${MFLAGS} clean); done
	rm -rf ${MKDIRS}

