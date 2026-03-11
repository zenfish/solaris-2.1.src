#! /bin/sh
#
# Set up the package demo.  The idea is we want to run the
# executable from the hard disk, not the CD-ROM.  We also
# need the installed package hierarchy /var/sadm/pkg on the
# hard disk in order to get an accurate simulation.

CDROMROOT=/cdrom/demo/pkg
SADMDIR=/var/tmp/pkg/sadm/pkg
DEMOROOT=/var/tmp/pkg

#
# Clean up previous setup

echo -n "Removing previously installed files from $DEMOROOT..."
rm -rf $DEMOROOT/*
echo "done."

#
# Make the package hierarchy directory.  For this demo,
# this is /var/tmp/sadm/pkg, NOT /var/sadm/pkg.

echo -n "Making installed package hierarchy directory $SADMDIR..."
mkdir -p $SADMDIR
if [ -d $SADMDIR ]; then
	echo done.
else
	echo failed.
	exit 1
fi

#
# Copy over the installed package directories

echo "Populating installed package hierarchy from CD-ROM ($CDROMROOT/SADM)"
echo -n "This may take a few minutes..."
cp -rp $CDROMROOT/SADM/* $SADMDIR
echo "done."

#
# Install the demo binary itself

echo -n "Copying demo binary \"pkgdemo\" to $DEMOROOT..."
cp -rp $CDROMROOT/pkgdemo $DEMOROOT
echo "done."

echo "The demo is ready to run.  Type \"$DEMOROOT/pkgdemo\" to execute it."
echo "Note:  you should not have to execute this script again".
