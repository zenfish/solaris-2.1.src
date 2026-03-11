#!/bin/sh
#
#       @(#)check.sh 1.18 92/10/08 SMI
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# This shell script is for checking the validity of rules,
# begin, classes, finish, and probes.
#
# 

# comment out DEBUG line for no debugging
#DEBUG=0

# cannot I18N this script since it runs on 4.x & 5.x systems

PATH=/usr/ucb:/usr/sbin/install.d:${PATH}
export PATH

# user config file
myname=`basename $0`

E_PROBE_ARG=10
E_PROBE_NOT_FOUND=11
E_CMP_NOT_FOUND=12
E_CMP_ARGS=13
E_CMP_ANDS=14
E_CLASS_NOT_FOUND=15
E_BAD_CLASS=16
E_FINISH_NOT_FOUND=17
E_LACK_ARGS=18
E_BEGIN_NOT_FOUND=19
E_NO_BEGIN_TO_DERIVE=20
E_SHORT_ARGS=21
E_EXCESS_ARGS=22
E_DUP_INST_TYPE=23
E_INV_INST_TYPE=24
E_DUP_SYS_TYPE=25
E_INV_SYS_TYPE=26
E_DUP_PRODUCT=27
E_DUP_PART_TYPE=28
E_INV_PART_TYPE=29
E_INV_MNT_PT=30
E_INV_OPTION=31
E_NO_INST_TYPE=32
E_NO_SYS_TYPE=33
E_NO_PRODUCT=34
E_NO_PARTITION=35
E_NO_META=36
E_DUP_META=37

#
# fatal_error
#
# Purpose : print appropriate error according to $1
#
# Return Value : nil
#
fatal_error () {

	echo ""				# through in a return
	echo -n "line ${ln} in ${in_file}: "
	
	case ${1} in
	${E_LACK_ARGS})
		echo "syntax: there must be at least 2 items on a line"
		;;
	${E_PROBE_ARG})
		echo "a probe can only have one argument"
		;;
	${E_PROBE_NOT_FOUND})
		echo "probe function: ${second} undefined"
		;;
	${E_CMP_NOT_FOUND})
		echo "match key: ${first} undefined"
		;;
	${E_CMP_ARGS})
	     	echo "${fourth} should specify a class"
		;;
	${E_CMP_ANDS})
		echo "${third} should be: &&"
		;;
	${E_CLASS_NOT_FOUND})
		echo "class file missing: ${fourth}"
		;;
	${E_BAD_CLASS})
		echo "error in class specification: ${fourth}"
		;;
	${E_FINISH_NOT_FOUND})
		echo "finish script undefined: ${fifth}"
		;;
	${E_BEGIN_NOT_FOUND})
		echo "begin script undefined: ${third}"
		;;
	${E_NO_BEGIN_TO_DERIVE})
		echo "missing begin script for derived class"
		;;
	${E_SHORT_ARGS})
		echo "syntax: this keyword requires more arguments"
		;;
	${E_DUP_INST_TYPE})
		echo "duplicate install type specification"
		;;
	${E_INV_INST_TYPE})
		echo "invalid install type specification"
		;;
	${E_DUP_SYS_TYPE})
		echo "duplicate system type specification"
		;;
	${E_INV_SYS_TYPE})
		echo "invalid system type specification"
		;;
	${E_DUP_PRODUCT})
		echo "duplicate product specification"
		;;
	${E_DUP_PART_TYPE})
		echo "duplicate partitioning specification"
		;;
	${E_INV_PART_TYPE})
		echo "invalid partitioning specification"
		;;
	${E_INV_MNT_PT})
		echo "invalid mount point specified"
		;;
	${E_INV_OPTION})
		echo "third argument must be 'add' or 'delete'"
		;;
	${E_NO_INST_TYPE})
		echo "no install type specified"
		;;
	${E_DUP_META})
		echo "multiple configuration clusters specified"
		;;
	esac

	echo "${ln}:	${line}"
	exit 1
}

#
# get_functions
#
# Purpose : find all the function headers within the file ${1}
#
# Return Value : list of functions 
#
get_functions() 
{
	while read first rest ; do 
		case ${first} in 
		\#*)	# comment 
			continue 
			;;
		"")	# blank line
			continue
			;;
		esac
	
		# take out comments at end of line, and white space before
		# comment.  this does have the side effect of not allowing
		# any '#' to be in the grammer, but that is acceptable.

		tmp_rest=`echo ${rest} | sed 's/[	 ]*\#.*$//'`
	
		set -- ${first} ${tmp_rest}

		line="${first} ${tmp_rest}"

		if echo ${line}|grep '[a-zA-Z_][a-zA-Z0-9_]*[ 	]*()' >/dev/null
		then
		func=`expr "$line" : '\([a-zA-Z_][a-zA-Z0-9_]*\)[ 	]*()'`
			echo ${func}
			if [ ! -z "${DEBUG}" ]; then
				echo ${func} > /dev/tty
			fi
		fi

	done < ${1}
	return 0
}

#
# warning_msg
#
# Purpose : print appropriate warning msg according to $1
#
# Return Value : nil
#
warning_msg () {

	echo ""				# through in a return
	echo -n "${line}: "
	
	case ${1} in
	${E_EXCESS_ARGS})
		echo "warning: too many arguments for this keyword"
		;;
	${E_SHORT_ARGS})
		echo "warning: should have 'add' or 'delete' as third keyword"
		;;
	${E_NO_SYS_TYPE})
		echo "warning: no system type specified"
		;;
	${E_NO_PRODUCT})
		echo "warning: no product specified"
		;;
	${E_NO_PARTITION})
		echo "warning: no partitioning specified"
		;;
	${E_NO_META})
		echo "warning: no configuration cluster specified"
		;;
	esac

	echo ""
}

#
# create_derived_file
#
# Purpose : create the derived file which will have comments and blank
#	    lines stripped
#
# Inputs : ${1}  input file name
#	   ${2}  output file name
#
# Returns : none
#
create_derived_file() 
{
	awk -F\# '{print $1}' ${1} | awk 'NF != 0 {print}' \
		| sed 's/^[	]*//g' > ${2}

}

#
# append_checksum
#
# Purpose : append a checksum to the end of the file
#
# Inputs : ${1}  input file name
#
# Returns : 0  okay
#           1  error
#
append_checksum ()
{
	in_file="${1}"
	chksum=`/bin/sum ${in_file} | /bin/awk '{print $1}'`
	echo "# version=1 checksum=${chksum}" >> ${in_file}
	if [ $? -ne 0 ]; then
		return 1
	fi
	return 0
}

#
# check_sourcing
#
# Purpose : source the input files to see if they actually will run fine and
#	    see if the functions found all get set  
#
# Inputs : ${1} 
#
# Ret Val: 1 if an error ocurred.

check_sourcing () {

	# now let's source the file in a sub-shell and see if it set's the
	# functions  

cat <<XXX > /tmp/shell.sh.$$
. ./${1}
set > /tmp/set.output.$$
XXX
	/sbin/sh /tmp/shell.sh.$$
	if [ $? -ne 0 ]; then
		echo "${1} could not be sourced, please fix it"
		return 1
	fi
	
	for probe in `get_functions ${1}`
	do
		if grep ${probe}'(){' /tmp/set.output.$$ >/dev/null 2>&1; then
			continue
		else
			echo "WARNING: function ${probe} not found in file ${1}"
		fi
	done
	/bin/rm -f /tmp/shell.sh.$$ /tmp/set.output.$$
	return 0
}

# XXX needs work
# check the final profile file
check_profile()
{
	# XXX right now pfcheck is binary - will change to sh in future
	if [ -f /etc/vfstab ]; then
		if [ -f $1 ]; then
			pfcheck $1 $2
			if [ $? -ne 0 ]; then
				fatal_error ${E_BAD_CLASS}
			fi
		fi
	fi
}

#
# check_input_file
#
# Purpose : check syntax of input file (profile) 
#
# Return Value : 1 if error found
#
# Inputs : ${1}  input file
#
check_input_file () 
{
	in_file="${fourth}"
	ln=0
	INSTALL=""
	SYSTEM=""
	PRODUCT=""
	PARTITION=""
	META=""
	while read fld1 rest ; do 
	      	ln=`expr ${ln} + 1`
		case ${fld1} in 
		\#*)	# comment 
			continue 
			;;
		"")	# blank line
			continue
			;;
		esac
	
	
		# take out comments at end of line, and white space before
		# comment.  this does have the side effect of not allowing
		# any '#' to be in the grammer, but that is acceptable.

		tmp_rest=`echo ${rest} | sed 's/[	 ]*\#.*$//'`
		set -- ${fld1} ${tmp_rest}
		line="${fld1} ${tmp_rest}"

		if [ $# -lt 2 ]; then
			fatal_error ${E_LACK_ARGS}
		fi
	
		if [ $# -ge 3 ]; then
			fld3=$3
		else
			fld3=""
		fi
	
		# grab the second arg
		fld2=$2
	
		# convert keyword to upper case
		keyword=`echo ${fld1} | tr '[a-z]' '[A-Z]'`

		# find keyword
		case ${keyword} in
		INSTALL_TYPE) 	# check for too many arguments
				if [ "${fld3}X" != "X" ]; then
					warning_msg ${E_EXCESS_ARGS}
				fi

				# check for duplicate specification
				if [ "${INSTALL}X" != "X" ]; then
					fatal_error ${E_DUP_INST_TYPE}
				fi

				# check for valid value
				INSTALL=`echo ${fld2} | tr '[a-z]' '[A-Z]'`
				if [ "${INSTALL}" != "INITIAL_INSTALL" ]; then
					fatal_error ${E_INV_INST_TYPE}
				fi
				;;

		SYSTEM_TYPE)	# check for too many arguments
				if [ "${fld3}X" != "X" ]; then
					warning_msg ${E_EXCESS_ARGS}
				fi

				# check for duplicate specification
				if [ "${SYSTEM}X" != "X" ]; then
					fatal_error ${E_DUP_SYS_TYPE}
				fi

				# check for valid value
				SYSTEM=`echo ${fld2} | tr '[a-z]' '[A-Z]'`
				if [ "${SYSTEM}" != "STANDALONE" ]; then
					fatal_error ${E_INV_SYS_TYPE}
				fi
				;;

		PRODUCT)	# check for too few arguments
				if [ "${fld3}X" = "X" ]; then
					fatal_error ${E_LACK_ARGS}
				fi

				# check for duplicate specification
				if [ "${PRODUCT}X" != "X" ]; then
					fatal_error ${E_DUP_PRODUCT}
				fi
				;;

		PARTITIONING)	# check for too many arguments
				if [ "${fld3}X" != "X" ]; then
					warning_msg ${E_EXCESS_ARGS}
				fi

				# check for duplicate specification
				if [ "${PARTITION}X" != "X" ]; then
					fatal_error ${E_DUP_PART_TYPE}
				fi

				# check for valid value
				PARTITION=`echo ${fld2} | tr '[a-z]' '[A-Z]'`
				if [ "${PARTITION}" != "EXISTING" -a  \
					"${PARTITION}" != "DEFAULT" ]; then
					fatal_error ${E_INV_PART_TYPE}
				fi
				;;

		FILESYS)	# check for too few arguments
				if [ $# -ne 4 ]; then
					fatal_error ${E_SHORT_ARGS}
				fi

				if [ "$2" != "any" ]; then
					fatal_error ${E_INV_PART_TYPE}
				fi

				# check for invalid arguments
				MOUNT=`echo $4 | sed 's/\(.\).*/\1/'`
				SWAP=`echo $4 | tr '[a-z]' '[A-Z]'`
				if [ "${MOUNT}" != "/" -a  \
					"${SWAP}" != "SWAP" ]; then
					fatal_error ${E_INV_MNT_PT}
				fi
				;;

		SWAPFILE)	# check for too few arguments
				if [ "${fld3}X" = "X" ]; then
					fatal_error ${E_LACK_ARGS}
				fi

				# check for invalid arguments
				MOUNT=`echo ${fld2} | sed 's/\(.\)\(.*\)/\1/'`
				if [ "${MOUNT}" != "/" ]; then
					fatal_error ${E_INV_MNT_PT}
				fi
				;;

		CLUSTER)	# check for too few arguments
				if [ "${fld3}X" = "X" ]; then
					fld3=ADD
				fi

				# XXX hardcode meta-clusters. they are fairly
				# static, so this should be ok
				if [	"${fld2}" = "SUNWCall" -o \
					"${fld2}" = "SUNWCprog" -o \
					"${fld2}" = "SUNWCuser" -o \
					"${fld2}" = "SUNWCreq" ]; then
					if [ "${META}X" = "X" ]; then
						META=${fld2}
					else
						fatal_error ${E_DUP_META}
					fi
				else
					ARG=`echo ${fld3} | tr '[a-z]' '[A-Z]'`
					if [ "${ARG}" != "ADD" -a \
						"${ARG}" != "DELETE" ]; then
						warning_msg ${E_INV_OPTION}
					fi
				fi

				;;

		PACKAGE)	# check for too few arguments
				if [ "${fld3}X" = "X" ]; then
					fld3=ADD
				fi

				# check for valid value
				ARG=`echo ${fld3} | tr '[a-z]' '[A-Z]'`
				if [ "${ARG}" != "ADD" -a \
					"${ARG}" != "DELETE" ]; then
					warning_msg ${E_INV_OPTION}
				fi
				;;
		esac
	done 

	if [ "${INSTALL}X" = "X" ];then
		fatal_error ${E_NO_INST_TYPE}
	fi
	if [ "${SYSTEM}X" = "X" ];then
		warning_msg ${E_NO_SYS_TYPE}
	fi
	# if [ "${PRODUCT}X" = "X" ];then
	#	warning_msg ${E_NO_PRODUCT}
	# fi
	if [ "${PARTITION}X" = "X" ];then
		warning_msg ${E_NO_PARTITION}
	fi
	if [ "${META}X" = "X" ];then
		warning_msg ${E_NO_META}
	fi

}	

#
# check_rule_file
#
# Purpose : check syntax of input file (rules) and
#           create derived file
#
# Return Value : 1 if error found
#
# Inputs : ${1}  input file
#
check_rule_file () 
{
	in_file="${1}"
	ln=0
	while read first rest ; do 
	      	ln=`expr ${ln} + 1`
		case ${first} in 
		\#*)	# comment 
			continue 
			;;
		"")	# blank line
			continue
			;;
		esac
	
	
		# take out comments at end of line, and white space before
		# comment.  this does have the side effect of not allowing
		# any '#' to be in the grammer, but that is acceptable.

		tmp_rest=`echo ${rest} | sed 's/[	 ]*\#.*$//'`
	
		set -- ${first} ${tmp_rest}
		line="${first} ${tmp_rest}"
	
		if [ $# -lt 2 ]; then
			fatal_error ${E_LACK_ARGS}
		fi
	
		# grab the second arg
		second=$2

		# check out probes
		if [ ${first}"X" = "probeX" ]; then
			# probe can only have 2 args per line
			if [ $# != 2 ]; then
				fatal_error ${E_PROBE_ARG}
			fi
	
	
			# find the probe function in ${CHECK_PROBE} or
			# ${CUSTOM_PROBS} we can't force the { to be on the
			# same line, unfortunately 
	
			grep "probe_${second}[ 	]*()" ${CHECK_PROBE} >/dev/null
			rc1=$?
			# if we found it alread, don't look anymore
			if [ $rc1 -ne 0 ]; then
				grep "probe_${second}[ 	]*()" \
						${PROBES} > /dev/null 2>&1
				rc2=$?
			else
				rc2=0
			fi
			if [ $rc1 -ne 0 -a $rc2 -ne 0 ]; then
				fatal_error ${E_PROBE_NOT_FOUND}
			fi

			continue	# one probe per line and it passed....
		fi # for a probe
	
		if [ "${first}X" = "!X" ];then
			# eat it
			first=$2
			second=$3
			shift
		fi

		# we know it's not a probe, so let's shift, we know we have
		# >= 2 args 
		shift;shift
		
		# check for quoted 2nd arg
		if [ "$second" = "-" ]; then
			arg="--"
		else
			arg=$second
		fi
		q=`expr $arg : '\(.\).*'`
		if [ "$q" = "'" ]; then
			q=`expr $arg : '.*\(.\)'`
			while [ "$q" != "'" ];
			do
				second="$second $1"

				if [ "$1" = "-" ]; then
					arg="--"
				else
					arg=$1
				fi
				q=`expr $arg : '.*\(.\)'`

				shift
			done
		fi

		# now we are dealing with the cmp's (compares).....
		while [ $# -gt 1 ]; do
			# must be a comparison, so go compare things
			third=$1		# either BEGIN or &&
			fourth=$2		# either CLASS or ! or a cmp
			fifth=$3		# either FINISH or ...
			shift; shift; shift
		
			# run the comparison function
			# find the probe function in ${CHECK_PROBE}
			# can't force the { to be on the same line, 
			# unfortunately
			grep "cmp_${first}[ 	]*()" ${CHECK_PROBE} > /dev/null
			rc1=$?

			# if we found it already, don't look anymore
			if [ $rc1 -ne 0 ]; then
				grep "cmp_${first}[ 	]*()" \
					${PROBES} > /dev/null
				rc2=$?
			else
				rc2=0
			fi
			if [ $rc1 -ne 0 -a $rc2 -ne 0 ]; then
				fatal_error ${E_CMP_NOT_FOUND}
			fi
		
			# if &&, we have more comparisons to do
			if [ "${third}X" = "&&X" ]; then
		   		if [ "${fourth}X" = "!X" ]; then
					first=${fifth}
					second=$1
					shift
				else
					first=${fourth}
					second=${fifth}
				fi

				# check for quoted 2nd arg
				if [ "$second" = "-" ]; then
					arg="--"
				else
					arg=$second
				fi
				q=`expr $arg : '\(.\).*'`
				if [ "$q" = "'" ]; then
					q=`expr $arg : '.*\(.\)'`
					while [ "$q" != "'" ];
					do
						second="$second $1"
	
						if [ "$1" = "-" ]; then
							arg="--"
						else
							arg=$1
						fi
						q=`expr $arg : '.*\(.\)'`

						shift
					done
				fi

			     	# more to go
				if [ ! $# -ge 2 ]; then
				   	fatal_error ${E_CMP_ARGS}  	
				fi
				continue
			elif [ $# -ne 0 ]; then
				fatal_error ${E_CMP_ANDS}
			fi

			# here 3rd should be begin, 4th class, 5th finish
			if [ "${third}" != "-" -a ! -f ${third} ]; then
				fatal_error ${E_BEGIN_NOT_FOUND}
			fi

			case "${fourth}" in
			"-")	# null
				;;
			"=")	# derived, must have begin
				if [ ! -f ${third} ]; then
					fatal_error ${E_NO_BEGIN_TO_DERIVE}
				fi
				# XXX how to check this?
				;;
			*)	# a file name
				if [ ! -f ${fourth} ]; then
					fatal_error ${E_CLASS_NOT_FOUND}
				fi
				;;
			esac

			if [ "${fifth}" != "-" -a ! -f ${fifth} ]; then
				fatal_error ${E_FINISH_NOT_FOUND}
			fi

			# null profile, nothing to check
			if [ "${fourth}" = "-" ]; then
				break;
			fi

			# check input file using check_input file
			echo "Checking validity of ${fourth} file..."
			check_input_file < ${fourth}
			if [ $? -ne 0 ]; then
				exit 1
			fi

			if [ "${CDROM}x" != "x" ]; then
				check_profile ${fourth} ${CDROM}
				if [ $? -ne 0 ]; then
					exit 1
				fi
			fi
	
			break
		done
	done < ${in_file}
}	

usage () {
	echo "Usage: ${myname} [-p <path to Solaris 2.x install CD-ROM>]"
	exit 1
}
	
	
###################
# MAIN 
###################

# Parse the command line options. All options must be by a seperated by a space
#
while [ "$1"x != "x" ]; do
	case $1 in
	-p) if [ ! "$2" ]; then
		usage
	    fi
	    CDROM=$2
	    i_dir=`echo ${CDROM}/export/exec/*.Solaris*/sbin/install.d`
	    if [ ! -f ${i_dir}/chkprobe ]; then
		echo "Error: $2 is not a valid Solaris 2.x install CD-ROM"
		exit 1
	    fi
	    PATH=${i_dir}:${PATH}
	    export PATH
	    shift 2;;
	*)  # -anything else is an unknown argument
	    usage
	    ;;
	esac
done

RULES=rules
CHECK_PROBE=`which chkprobe`
PROBES=probes
# CLASSES=classes
# FINISH=finish

if [ ! -x "${CHECK_PROBE}" ]; then
	echo "Error: unable to find tools that reside in install.d directory"
	usage
fi

# check rule file using check_rule_file
echo "Checking validity of ${RULES}..."
check_rule_file ${RULES}
if [ $? -ne 0 ]; then 
	exit 1
fi
create_derived_file ${RULES} ${RULES}.ok
append_checksum ${RULES}.ok
[ $? -ne 0 ] && exit 1

echo "The auto-install configuration is ok."
