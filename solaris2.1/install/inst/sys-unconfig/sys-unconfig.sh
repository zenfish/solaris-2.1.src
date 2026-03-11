#! /bin/sh
#
# @(#)sys-unconfig.sh 1.291/07/12 SMI
#

PATH=/usr/ucb:${PATH}
YP_SERV_FILE="/var/yp/binding/`domainname`/ypservers"
HOSTS_FILE="/etc/inet/hosts
NETMASKS_FILE="/etc/inet/netmasks"
NIS_COLD_START="/var/nis/NIS_COLD_START"

#
#	test for user = root
#

if [ `/usr/ucb/whoami` != "root" ]; then
	echo	You must be root to run $0
	exit 1
fi

#
#
echo
echo	"  WARNING"
echo
echo	"This program will unconfigure your system.  It will cause the system"
echo	"to revert to a \"blank\" system - it will not have a name or know"
echo	"about other machines or networks."
echo
echo	"This program will also halt your system."
echo
echo -n	"Do you wish to continue (y/n) ? "
read answer
case ${answer} in
"y"|"yes"|"Y"|"YES")
	# confirm again
	clear
	echo
	echo
	echo
	echo	"            ********** LAST CHANCE **********"
	echo
	echo	"You are about to remove the system's name, IP address and"
	echo	"NIS domainname."
	echo
	echo	"The machine will also be halted."
	echo
	echo 	"You will have to supply configuration information"
	echo	"the next time this machine is booted."
	echo
	echo -n	"Do you still want to continue (y/n) ? "
	read answer
	case ${answer} in
	"y"|"yes"|"Y"|"YES")
		# do nothing - just continue
		;;
	*)
		echo $0 stopped at your request
		exit 0
		;;
	esac
	;;
*)
		echo $0 stopped at your request
		exit 0
		;;

esac

# no turning back, turn off traps
trap '' 1 2 15

#
#	next, restore /etc/hosts to original condition
# 	but, first, append the current hosts file in /etc/hosts.saved
#
echo "#################" >> ${HOSTS_FILE}.saved
cat ${HOSTS_FILE} >> ${HOSTS_FILE}.saved
echo "#################" >> ${HOSTS_FILE}.saved 
echo "#" > ${HOSTS_FILE}
echo "# Sun Host Database" >> ${HOSTS_FILE}
echo "#" >> ${HOSTS_FILE}
echo "# If the NIS is running, this file is only consulted when booting" >> ${HOSTS_FILE}
echo "#" >> ${HOSTS_FILE}
echo "127.0.0.1	localhost loghost" >> ${HOSTS_FILE}
echo "#" >> ${HOSTS_FILE}
#
#	fix hostname(s)
#
rm -f /etc/hostname.???[0-9]
rm -f /etc/nodename

#
#	de-configure loopback name-to-address mapping files
for file in /etc/net/*
do
	if [ -d ${file} -a -f ${file}/hosts ]; then
		echo >${file}/hosts
	fi
done

#
#	remove netmasks
rm -f /etc/inet/netmasks

#
#	fix domainname
#
rm -f /etc/defaultdomain

#
#	de-configure default router
rm -f /etc/defaultrouter

#
#	turn NIS off
#
if [ -f ${YP_SERV_FILE} ]; then
	rm -f ${YP_SERV_FILE}
fi

#
#	turn NIS+ off
if [ -f ${NIS_COLD_START} ]; then
	rm -f ${NIS_COLD_START}
fi

#
#	now restore the local time zone to default 
#
sed "s/TZ=.*$/TZ=PST8PDT/" /etc/TIMEZONE >/tmp/TIMEZONE
cp /tmp/TIMEZONE /etc/TIMEZONE

echo
echo 	"System unconfiguration complete, halting system.  "
#
#
echo
/usr/sbin/init 0

exit 0
