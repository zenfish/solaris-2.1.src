#! /bin/ksh

# @(#)abmerge.ksh	1.7 10/31/91 Copyright 1991 Sun Microsystems, Inc.

#
# WARNING! THIS A ksh SCRIPT, *NOT* A sh SCRIPT!
#

#
# This is a facility to merge multiple collections
#
#
# Merges a collection into a meta file
#
# Arguments
#
# abmerge -m <dir> -n <name> <list of bookinfo files>
#

#
# If ENV is set, get rid of it and feed ourselves back to ksh.
# The aliases etc. in $ENV can cause a lot of trouble
#
if [ "X$ENV" != "X" ]; then
	unset ENV
	exec ksh $0 $@
	print -u2 "Error execing ksh ... exiting"
	exit 1
fi

#
# Conventions:
#
# Non-exported variables start with lower case characters, and are mixed case
# Exported variables are all upper case characters
# Function names start with upper case characters, and are mixed case
# Functions are in alphabetic order of the names
# Functions have only one entry and exit point (no returns in the middle)
#

#
# Set the PATH
#
PATH=/usr/bin:/bin:/usr/ucb:/usr/ccs/bin:/usr/sbin:/sbin:$PATH:.

#
# Global variables
#
RANDOM=$(date +%y%m%d\%M\%S)
integer exitValue=0

#
# Name of this program
#
prog=`print $0 | sed -e 's,.*/,,g'`

#
# Export variables
#

export PATH

#
# Function definitions
#

#
# Validate the arguments passed to this program
#
function CheckArguments
{
#
# Local variables
#
	typeset bookinfo
	integer	maxcolls=18
	integer retValue=0

	if (($# < 2)); then
		PrintErrMsg "$prog: ERROR - please specify at least " \
			"two collections to be merged"
		Usage
		retValue=1
	fi

	while (($retValue == 0 && $# > 0)); do
		bookinfo=$1
		CheckFileAccess $bookinfo ||
		{
			retValue=1
		}
		shift
	done

	if (($retValue == 0)); then
		if [ "${metadir:-NotSet}" = "NotSet" ]; then
			Usage
			PrintErrMsg "$prog: ERROR - please specify " \
				"destinaton for meta collection"
			retValue=1
		elif [ "${colname:-NotSet}" = "NotSet" ]; then
			Usage
			PrintErrMsg "$prog: ERROR - please specify name of " \
				"meta collection"
			retValue=1
		elif (($# > $maxcolls)); then
			PrintErrMsg "$prog: ERROR - the maximum of " \
				"collections that can be merged is $maxcolls"
			retValue=1
		fi
	fi

	return $retValue
}

#
# Make sure that $1 is a file, is not zeroed, and is readable
#
function CheckFileAccess
{
#
# Arguments
#
	typeset	file=$1; shift
#
# Local variables
#
	integer	retValue=0

	if [[ ! -s $file ]]; then
		PrintErrMsg "$prog: ERROR - \"$file\" is a " \
			"zero sized file or does not exist"
		retValue=1
	elif [[ ! -f $file ]]; then
		PrintErrMsg "$prog: ERROR - \"$file\" is not a " \
			"regular file"
		retValue=1
	elif [[ ! -r $file ]]; then
		PrintErrMsg "$prog: ERROR - \"$file\" do not " \
			"have permission to read"
		retValue=1
	fi

	return $retValue
}

#
# Clean up
#
function CleanUp
{
	rm -f /tmp/$prog.$$.*

	return 0
}

#
# Create meta bookinfo file
#
function CreateMetaBookInfo
{
#
# Arguments
#
	typeset col=$1; shift
	typeset dir=$1; shift
#
# Local variables
#
	typeset bookinfo="$dir/bookinfo"
	integer retValue=0
	typeset tmpColls=$(CreateTmpFile)
	typeset tmpBooks=$(CreateTmpFile)

	print "Creating $bookinfo ... "
#
# Put in the entry for the meta collection
#
	print "$col:$dir:$dir:$dir/$col:Sun Microsystems AnswerBook" > \
		$bookinfo

	while (($retValue == 0 && $# > 0)); do
		file="$1"; shift
#
# Pick out valid collections (comment out client server collections)
#
		awk -F: '
		{
			if ($0 !~ /^\#/ && length($4) != 0) {
				if (index($4, "@")) {
					print "#", $0
				}
				else {
					print $0
				}
			}
		}' $file >> $tmpColls ||
		{
			retValue=1
		}
#
# Pick out valid books from bookinfo
#
		(($retValue == 0)) && \
		awk -F: '
		{
			if (length($4) == 0 && $0 !~ /^\#/) {
				if ($4 == "") {
					print $0
				}
			}
		}' $file >> $tmpBooks ||
		{
			retValue=1
		}
	done
#
# Sort and remove duplicate collection entries
#
	(($retValue == 0)) && sort $tmpColls | uniq >> $bookinfo && \
		sort $tmpBooks | uniq >> $bookinfo || \
	{
		retValue=1
	}

	rm -f $tmpColls $tmpBooks

	return $retValue
}

#
# Create meta cfg file
#
function CreateMetaCfgFile
{
	col=$1; shift
	dir=$1; shift
#
# Local variables
#
	typeset cfgFile="$dir/$col.cfg"; cp /dev/null $cfgFile
	integer cntr=1
	integer retValue=0

	print "Creating $cfgFile ..."

	while (($retValue == 0 && $# > 0)); do
		bookinfo="$1"; shift
		cfgBaseName="$(GetCollDir $bookinfo)"

		if echo $cfgBaseName | egrep '@'; then
			PrintErrMsg "$prog: ERROR - \"$cfgBaseName\" " \
				"seems to be a networked collection - it " \
				"cannot be merged"
			retValue=1
			continue
		else
			tmpcfg=$cfgBaseName.cfg
		fi

		CheckFileAccess $tmpcfg ||
		{
			retValue=1
			continue
		}

		echo "COL$cntr":$tmpcfg >> $cfgFile
		cntr=$cntr+1
	done

	return $retValue
}
		
#
# Create meta keys file
#
function CreateMetaKeysFile
{
#
# Arguments
#
	typeset col=$1; shift
	typeset destdir=$1; shift
#
# Local variables
#
	integer retValue=0
	typeset keys="$destdir/Keys"
	typeset tmp=$(CreateTmpFile)

	print "Creating $keys ..."

	print "# Collection Keywords for $col" > $keys

	while (($retValue == 0 && $# > 0)); do
		bookinfo=$1; shift
		keyDir=$(GetCollDir $bookinfo | sed -e 's,\(.*\)/.*$,\1,')
		file="$keyDir/Keys"

		if CheckFileAccess $file; then
			egrep -v '(Header Line)' $file >> $tmp
		else
			retValue=1
			continue
		fi
	done

	if (($retValue == 0)); then
		sort $tmp | uniq >> $keys
	fi

	rm -f $tmp

	return $retValue
}
#
# Create a temporary file of the form /tmp/$prog.$$.<sequence no>
#
function CreateTmpFile
{
	typeset file=/tmp/$prog.$$.$RANDOM

	if [[ -s $file ]]; then
		while [[ -s $file ]]; do
			file=/tmp/$prog.$$.$RANDOM
		done
	fi

	cp /dev/null $file
	print "$file"

	return 0
}

#
# Create meta dbm file
#
function CreatedbmFile
{
#
# Arguments
#
	typeset col=$1; shift
	typeset dir=$1; shift
#
# Local variables
#
	integer retValue=0

	print "Creating $dir/$col.xtoc ... "

# Call xtocmerge
	xtocmerge -m $dir -n $col $* ||
	{
		retValue=1
	}

# Call bookgen
	print "Creating $dir/$col.dir & $dir/$col.pag ... "

	(($retValue == 0)) && (cd $dir; dbgen $col.xtoc $col $dir/$col) ||
	{
		retValue=1
	}

	return $retValue
}

#
# Given a valid bookinfo file, pick off the collection directory
#
function GetCollDir
{
#
# Local variables
#
	integer retValue=0

	if (($# != 1)); then
		PrintErrMsg "GetCollDir: ERROR - incorrect number of args. " \
			"expecting 1, got $#"
		retValue=1
	fi
#
# Arguments
#
	typeset bookinfo="$1"

	if (($retValue == 0)); then
		awk -F: '
		{
			if ($4 != "") {
				print $4
				exit
			}
		}' $bookinfo
	fi

	return $retValue
}

#
# Set up metadir
#
function SetupMetaDir
{
#
# Arguments
#
	typeset dir=$1
#
# Local variables
#
	integer retValue=0

 	if [ -d $dir ]; then
		if SaysYes "$dir already exists. Delete contents"; then
			rm -r $dir ||
			{
				PrintErrMsg "$prog: ERROR - could not " \
					"delete $dir"
				retValue=1
			}
		else
			print "Please delete directory, and try again."
			retValue=1
		fi
	fi

	if (($retValue == 0)); then
		mkdir $dir ||
		{
			PrintErrMsg "$prog: ERROR - could not create \"$dir\""
			retValue=1
		}
	fi

	return $retValue
}

#
# Print out Error Messages
#
function PrintErrMsg
{
	while (($# > 0)); do
		print -n -u2 "$1"
		shift
	done
	print -u2

	return 0
}

#
# Functions for asking yes or no questions
#

function SaysYes
{
	YesOrNo y "$@"
}

function SaysNo
{
	YesOrNo n "$@"
}

#
# $1	- is a response that causes us to return 0
# $2, $3, ... is the question to ask
#
function YesOrNo
{
#
# Arguments
#
	typeset gudAnzer="$1"; shift
#
# Local variables
#
	typeset answer
	typeset question
#
# Concatnate $2, $3, $4 etc. with a newline separating them
#

	while (($# > 0)); do
		question="$question\012$1"
		shift
	done
#
# Get the answer, and check to make sure the read succeeded. This is
# in case this program is called in a non-tty environment
#
	while [ "X$answer" = "X" ]; do
		print -n "$question [y|n]? "
		if read answer; then
			case "$answer" in
			"$gudAnzer"*)
				return 0
				;;
			[yn]*)
				return 1
				;;
			*)
				print
				print "Enter \"y\" or \"n\""
				answer=""
				;;
			esac
		else
			exit 1
		fi
	done
}

#
# Print usage message
#

function Usage
{
	PrintErrMsg "usage: $prog -m <dir> -n <name> bookinfo1 bookinfo2 " \
		"[ bookinfo3 ... ]"
}

#
# Process arguments
#

while getopts m:n: c; do
	case $c in
	m)
		metadir=$OPTARG
		;;
	n)
		colname=$OPTARG
		;;
	*)
		Usage
		exitValue=2
		;;
	esac
done

(($exitValue == 0)) &&
{

	trap 'PrintErrMsg "\012$prog: received a signal ... cleaning up"; \
		CleanUp; exit 1' HUP INT QUIT TERM

	integer nshift=$OPTIND-1
	shift $nshift
}

#
# Check args
#
(($exitValue == 0)) && CheckArguments $* ||
{
	exitValue=1
}

#
# Set up the directory where the meta-collection is to be located
#
(($exitValue == 0)) && SetupMetaDir $metadir ||
{
	exitValue=1
}

#
# Verify the arguments
#
(($exitValue == 0)) && CheckArguments $* ||
{
	exitValue=1
}

#
# Create meta Keys file
#
(($exitValue == 0)) && CreateMetaKeysFile $colname $metadir $* ||
{
	exitValue=1
}

#
# Create meta cfg file
#
(($exitValue == 0)) && CreateMetaCfgFile $colname $metadir $* ||
{
	exitValue=1
}

#
# Create meta bookinfo file
#
(($exitValue == 0)) && CreateMetaBookInfo $colname $metadir $* ||
{
	exitValue=1
}

#
# Create meta dbm file
#
(($exitValue == 0)) && CreatedbmFile $colname $metadir $* ||
{
	exitValue=1
}

CleanUp

exit $exitValue
