#! /bin/sh

SOURCEHOME=/export/share/source

CURRDIR=`pwd`
cd $SOURCEHOME

OWCONFIG=svr4-galactic
PATH=/opt/SUNWspro/bin:/usr/ccs/bin:/usr/bin:/usr/ucb:.:$SOURCEHOME/scripts
TARGET_SYS=SVR4
DESTDIR=$SOURCEHOME/proto-sun4-svr4
OPENWINHOME=$SOURCEHOME/proto-sun4-svr4
FULL_OW_BUILD=$SOURCEHOME
LD_RUN_PATH=/usr/openwin/lib
unset LD_LIBRARY_PATH
export TARGET_SYS DESTDIR PATH LD_RUN_PATH OPENWINHOME FULL_OW_BUILD OWCONFIG

make -k galactic 

cd packages
/bin/sh ../scripts/make_packages

cd $CURRDIR
exit 0
