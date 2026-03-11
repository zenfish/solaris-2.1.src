#!/bin/sh
#
#       @(#)discover4x.sh 1.10 92/07/13 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc. 
#

PATH=/usr/bin:/usr/sbin
export PATH

############ Initialization
SH_NAME="discover4x"
SOFTINFO_DIR="/var/sadm/softinfo"
EXPORT_DIR="/export"

USR_MARKER="etc/getty"
KVM_MARKER="trace"
ROOT_MARKER="dev/MAKEDEV"
SHARE_MARKER="sys"

############ Print an error and exit
die () {
    echo "$SH_NAME: $1 - Exiting..."
    exit $2
}

############ Decide if an architecture is supported
check_existing_arch () {
    usr_arch=$1
    kvm_arch=$2
    os=$3
    retval=0

    # make sure usr is there
    if [ ! -f "$EXEC_DIR/$usr_arch.$os/$USR_MARKER" ]
    then
	if [ -h "$EXEC_DIR/$usr_arch.$os" ]
	then
	    rm -f "$EXEC_DIR/$usr_arch.$os"
	fi
	retval=1
    fi

    # make sure kvm is there
    if [ ! -f "$KVM_DIR/$kvm_arch.$os/$KVM_MARKER" ]
    then
	if [ -h "$KVM_DIR/$kvm_arch.$os" ]
	then
	    rm -f "$KVM_DIR/$kvm_arch.$os"
	fi
	retval=1
    fi

    # make sure root is there
    if [ ! -f "$ROOT_DIR/proto.root.$os/$ROOT_MARKER" ]
    then
	retval=1
    fi

    # make sure share is there
    if [ ! -h "$SHARE_DIR/$os/$SHARE_MARKER" ]
    then
	if [ -h "$SHARE_DIR/$os" ]
	then
	    rm -f "$SHARE_DIR/$os"
	fi
	retval=1
    fi

    return $retval
}

############ Update architecture specific proto root
update_proto_root () {
    usr_arch=$1
    kvm_arch=$2
    os=$3

    proto_dir="$KVM_DIR/$kvm_arch.$os/proto.root"
    if [ ! -d "$proto_dir" ]
    then
	rm -f $proto_dir
	mkdir $proto_dir
    fi
    if [ ! -d "$proto_dir/sbin" ]
    then
	rm -f $proto_dir/sbin
	mkdir $proto_dir/sbin
    fi
    cp "$EXEC_DIR/$usr_arch.$os/bin/hostname" "$proto_dir/sbin/hostname" 
    ln "$KVM_DIR/$kvm_arch.$os/stand/vmunix" "$proto_dir/vmunix" 2> /dev/null
    ln "$KVM_DIR/$kvm_arch.$os/stand/kadb" "$proto_dir/kadb" 2> /dev/null
    ln "$KVM_DIR/$kvm_arch.$os/stand/sh" "$proto_dir/sbin/sh" 2> /dev/null
    boot_files="$KVM_DIR/$kvm_arch.$os/boot/*"
    for file in $boot_files
    do
	if [ ! -d $file ]
	then
	    ln $file "$proto_dir/sbin/`basename $file`" 2> /dev/null
	fi
    done
}

############ Update softinfo files to include an arch
update_softinfo () {
    usr_arch=$1
    kvm_arch=$2
    os=$3
    softinfo="$SOFTINFO_DIR/`echo $os | sed -e 's/\./_/'`"

    usr_path="USR_PATH=$usr_arch.all:$EXEC_DIR/$usr_arch.$os"
    kvm_path="KVM_PATH=$usr_arch.$kvm_arch:$KVM_DIR/$kvm_arch.$os"
proot_path="SPOOLED_ROOT=$usr_arch.$kvm_arch:$KVM_DIR/$kvm_arch.$os/proto.root"
    root_path="SPOOLED_ROOT=all.all:$ROOT_DIR/proto.root.$os"
    share_path="SHARE_PATH=all.all:$SHARE_DIR/$os"

    rootsize=`du -s $ROOT_DIR/proto.root.$os | sed 's/[ 	].*//'`
    rootsize=`expr $rootsize / 2`
    root_test="ROOT=all.all:reqd"
    root_line="ROOT=all.all:reqd,$rootsize,xxx"

    if [ -f $softinfo ]
    then
	# make sure USR_PATH is there
	fgrep -x -s $usr_path $softinfo > /dev/null
	if [ $? -ne 0 ]
	then
	    echo $usr_path >> $softinfo
	fi

	# make sure KVM_PATH is there
	fgrep -x -s $kvm_path $softinfo > /dev/null
	if [ $? -ne 0 ]
	then
	    echo $kvm_path >> $softinfo
	fi

	# make sure proot_path is there
	fgrep -x -s $proot_path $softinfo > /dev/null
	if [ $? -ne 0 ]
	then
	    echo $proot_path >> $softinfo
	fi

	# make sure SPOOLED_ROOT is there
	fgrep -x -s $root_path $softinfo > /dev/null
	if [ $? -ne 0 ]
	then
	    echo $root_path >> $softinfo
	fi

	# make sure SHARE_PATH is there
	fgrep -x -s $share_path $softinfo > /dev/null
	if [ $? -ne 0 ]
	then
	    echo $share_path >> $softinfo
	fi

	# make sure ROOT is there
	fgrep -s $root_test $softinfo > /dev/null
	if [ $? -ne 0 ]
	then
	    echo $root_line >> $softinfo
	fi
    else
	# write a new file from scratch
	echo "OS=sunos" > $softinfo
	echo "VERSION=`echo $os | sed -e 's/sunos\.//'`" >> $softinfo
	echo $usr_path >> $softinfo
	echo $kvm_path >> $softinfo
	echo $proot_path >> $softinfo
	echo $root_path >> $softinfo
	echo $share_path >> $softinfo
	echo $root_line >> $softinfo
    fi
}

############ Main
if [ ! -w $SOFTINFO_DIR ]
then
    die "you must be root to run this program" 1
fi

# look for an argument dir
if [ $# -ne 0 ]
then
    if [ $# -ne 1 ]
    then
	echo "Usage: $0 [ export_dir ]"
	exit 1
    else
	EXPORT_DIR=$1
    fi
fi

# finish initializing
EXEC_DIR="$EXPORT_DIR/exec"
KVM_DIR="$EXPORT_DIR/exec/kvm"
ROOT_DIR="$EXPORT_DIR/exec"
SHARE_DIR="$EXPORT_DIR/share"
cd $KVM_DIR
if [ $? -ne 0 ]
then
    die "Problems changing directory to $KVM_DIR" 1
fi

KVM_ARCHES="*"
for arch in $KVM_ARCHES 
do
    # Split each arch name into usr_arch kvm_arch 
    split=`echo $arch | sed -e 's/\./ /'`
    set -- $split
    if [ $# -eq 2 ]
    then
	KVM_ARCH=$1
	OS=$2
	USR_ARCH=`echo $KVM_ARCH | sed -e 's/\(sun.\).*/\1/'`

	# skip names that don't have 4.1. in their name
	echo $OS | grep -s "4\.1" > /dev/null
	if [ $? -eq 0 ]
	then
	    check_existing_arch $USR_ARCH $KVM_ARCH $OS
	    if [ $? -eq 0 ]
	    then
		echo "Setting up proto root for $KVM_ARCH arch"
		update_proto_root $USR_ARCH $KVM_ARCH $OS
		echo "Updating server databases to include $KVM_ARCH $OS support"
		update_softinfo $USR_ARCH $KVM_ARCH $OS $ROOTSIZE
	    else
		echo "Support for $KVM_ARCH clients must be added using install4x, if"
		echo "$KVM_ARCH clients are served by this machine."
	    fi
	fi
    fi
done
