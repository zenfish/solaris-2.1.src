#! /bin/ksh

# @(#)xtocmerge.ksh	1.6 10/31/91 Copyright 1991 Sun Microsystems, Inc.

#
# WARNING! THIS A ksh SCRIPT, *NOT* A sh SCRIPT!
#

#
# xtocmerge - a facility to merge together multiple AnswerBooks
#
# xtocmerge -m <dir> -n <name> <list of answerbook bookinfo files>
#

#
# If ENV is set, get rid of it and feed ourselves back to ksh.
# The aliases etc. in $ENV can cause us a lot of trouble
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
integer exitValue=0
typeset ssabDir=
RANDOM=$(date +%y%m%d\%M\%S)

#
# Name of this program
#
typeset prog=`print $0 | sed -e 's,.*/,,g'`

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
# Local variables used
#
	integer retValue=0

	if (($# < 2)); then
		PrintErrMsg "$prog: ERROR - please specify at least " \
			"two collections to be merged"
		Usage
		retValue=1
	elif [ "${metadir:-NotSet}" = "NotSet" ]; then
		Usage
		PrintErrMsg "$prog: ERROR - please specify the destination " \
			"directory for meta collection"
		retValue=1
	elif [ "${colname:-NotSet}" = "NotSet" ]; then
		Usage
		PrintErrMsg "$prog: ERROR - please specify the name of " \
			"meta collection"
		retValue=1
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
# See if there are any SSABs in the list of AnswerBooks
#
function CheckForSSAB
{
#
# Arguments
#
	typeset	abdirlist=$1; shift
#
# Local variables
#
	integer foundSSAB=0
	integer retValue=0

	set -- $(< $abdirlist)
#
# Make sure that all the AnswerBooks have an xtoc and if there are any
# SSABs, set the foundSSAB flag
#
	while (($retValue == 0 && $# > 0)); do
		xtoc="$1/ascii.xtoc"

		if CheckFileAccess $xtoc; then
			if IsSSAB $xtoc; then
				((foundSSAB+=1))

				ssabDir=$1
				
				if  (($foundSSAB > 1)); then
					PrintErrMsg "$prog: ERROR - there " \
						"are more than one System " \
						"AnswerBooks - cannot " \
						"merge multiple System " \
						"AnswerBooks."
					retValue=1
					continue
				fi
			fi

			print -n "$spath " >> $abdirList
		else
			retValue=1
			continue
		fi
		shift
	done

	return $retValue
}

#
# Clean up temporary files
#
function CleanUp
{
	rm -f /tmp/$prog.$$.*

	return 0
}

#
# Create the list of directories containing information about AnswerBooks
#
function CreateABDirList
{
#
# Arguments
#
	abdirList=$1; shift
#
# Local variables
#
	typeset bookinfo
	integer retValue=0
	typeset spath

	while (($# > 0 && $retValue == 0)); do
		bookinfo="$1"; shift
		spath="$(GetSearchPath $bookinfo)"

		if [[ -d $spath && -r $spath ]]; then
			if [[ -s "$spath/.mergelist" ]]; then
				tr "\012" " " < $spath/.mergelist >> $abdirList
			else
				print "$spath" >> $abdirList
			fi
		else
			PrintErrMsg "ERROR - \"$spath\" in \"$bookinfo\" " \
				"is not a directory or it does not have " \
				"read permission"
			retValue=1
		fi
	done

	return $retValue
}

#
# Create entries for All Sun Titles
#
function CreateAllTitlesEntry
{
	typeset bookinfo="$1"; shift
	typeset allTitlesEntries=$1; shift
	integer startId=$1; shift
#
# Pick out all the non-collection books that are not commented out,
# and create an entry for them.
#
	awk -F: '
	{
		if ($0 !~ /^\#/ && length($4) == 0) {
			if (length($5) == 0) {
				title = $1
			}
			else {
				title = $5
			}
			printf "\tid\t\t= TOP-%d-1\n", ++startId
			printf "\ttitle\t\t= %s\n", title
			printf "\tbook\t\t= <%s>\n\n", $1
		}
	}' startId=$startId $bookinfo >> $allTitlesEntries

	return 0
}

#
# Create entries in the TOC for the AnswerBooks
#
function CreateEntries
{
#
# Arguments
#
	typeset topLevelEntries=$1; shift
	typeset allTitlesEntries=$1; shift
	typeset metaXtocFile=$1; shift
	typeset abdirList=$1; shift
#
# Local variables
#
	typeset bookinfo
	integer cntr=1
	typeset dir
	integer startId=$(GetMaxIdNum $metaXtocFile)
#
# Create entries for all the UBABs but *NOT* for the SSAB
#
	while (($# > 0)); do
		bookinfo=$1
		shift

		dir=$(sed -n -e "$cntr P" $abdirList); ((cntr += 1))
#
# Don't do the SSAB if there's one in the list
#
		if [ "$dir" != "$ssabDir" ]; then

			((startId += \
				$(GetMaxIdNum $allTitlesEntries)))

			CreateTopLevelEntries $bookinfo $topLevelEntries \
				$startId
#
# Increment startId by the number of ids used
#
			((startId += \
				$(GetMaxIdNum $topLevelEntries)))

			CreateAllTitlesEntry $bookinfo $allTitlesEntries \
				$startId
		fi
	done

	EditMetaXtocFile $topLevelEntries $allTitlesEntries \
			$metaXtocFile ||
	{
		retValue=1
	}

	return $retValue
}

#
# Create the meta xtoc file
#
function CreateMetaXtocFile
{
#
# Arguments to this function
#
	typeset col=$1; shift
	typeset destdir=$1; shift
#
# Local variables
#
	typeset	abdirList="$destdir/.mergelist"; cp /dev/null $abdirList
	typeset metaXtocFile="$destdir/$col.xtoc"
	integer retValue=0


	CreateABDirList $abdirList $* && CheckForSSAB $abdirList ||
	{
		retValue=1
	}

	if (($retValue == 0)); then
#
# If there's a SSAB in the list, copy it's ascii xtoc file, otherwise
# copy the first UBAB's ascii xtoc file to the destination directory.
#
		if [[ "X$ssabDir" = "X" ]]; then
			xtocFile="$(sed -e 's, .*$,,' $abdirList)/ascii.xtoc"
		else
			xtocFile="$ssabDir/ascii.xtoc"
		fi
#
# Reset the TYPE to META
#
		cp /dev/null $metaXtocFile
		sed -e 's;^#[ ]*TYPE[ ]*=[ ]*..AB;#TYPE=META;' $xtocFile > \
			$metaXtocFile
#
# Create entries for the to-be-merged-ABs
#
		topLevelEntries=$(CreateTmpFile)
		allTitlesEntries=$(CreateTmpFile)

		CreateEntries $topLevelEntries $allTitlesEntries \
			$metaXtocFile $abdirList $* || \
		{
			retValue=1
		}
	fi

	return $retValue
}

#
# Create a top level entry in the TOC for each AnswerBook
#
function CreateTopLevelEntries
{
#
# Arguments
#
	typeset bookinfo="$1"; shift
	typeset topLevelEntries=$1; shift
	integer startId=$1; shift
#
# Local variables
#
	integer retValue=0

#
# Pick the collection books that are not commented out, and create an
# entry for it
#
	awk -F: '
	{
		if ($0 !~ /^\#/ && length($4) != 0 && ! index($4, "@")) {
			printf "id\t\t= TOP-%d-0\n", ++startId
			printf "title\t\t= %s\n", $5
			printf "book\t\t= <%s>\n\n", $1
		}
	}' startId=$startId $bookinfo >> $topLevelEntries ||
	{
		retValue=1
	}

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
# Insert entries for UBABs that are going to be merged into the
# metaXtocFile
#
# This routine will not work if there's an SSAB in the list of ABs to
# be merged. To merge SSABs, see InsertIntoSSAB()
#
function EditMetaXtocFile
{
	export topLevelEntries=$1; shift
	export allTitlesEntries=$1; shift
	typeset metaXtocFile=$1; shift

#
# Insert entries into meta xtoc file
#

	ed $metaXtocFile << End-of-Commands > /dev/null 2>&1
/^\# Insert UBABs here/
.-1r !sh -c "cat $topLevelEntries"
/^\# Insert UBAB books here/
.-1r !sh -c "cat $allTitlesEntries"
w
q
End-of-Commands
	unset topLevelEntries allTitlesEntries

	return 0
}

#
# Get largest id in an xtoc file
#
function GetMaxIdNum
{
	typeset xtocFile=$1; shift

	tmp=$(sed -n -e 's;[ 	]*id[ 	]*=[ 	]*.*-\([0-9]*\)-.*$;\1;p' \
		$xtocFile | sort -n | tail -1)

	if echo $tmp | egrep -v '[0-9]+' > /dev/null 2>&1; then
		print 0
	else
		print $tmp
	fi

	return 0
}

#
# Given a bookinfo file, get the full pathname to that AB's ASCII xtoc
#
function GetSearchPath
{
	typeset bookinfo=$1; shift

	integer	retValue=0

	awk -F: '
	{
		if ($0 !~ /^\#/ && length($4) != 0 && ! index($4, "@")) {
			nelems = split($4, pelems, "/")
			for (i = 1; i < nelems; i++) {
				if (length(pelems[i]) > 0)
					path = path "/" pelems[i]
			}
			printf "%s\n", path
			exit 0
		}
	}' $bookinfo ||
	{
		PrintErrMsg "ERROR - awk failed while processing \"$bookinfo\""
		retValue=1
	}

	return $retValue
}

#
#
#
function IsSSAB
{
	integer retValue=1

	if egrep 'TYPE=SSAB' $xtoc > /dev/null 2>&1; then
		retValue=0
	fi

	return $retValue
}

#
# Print out Error Messages
#
function PrintErrMsg
{
	while [ $# -gt 0 ]; do
		print -n -u2 "$1"
		shift
	done
	print -u2

	return 0
}

#
# Print usage message
#

function Usage
{
	PrintErrMsg "usage: $prog -m <dir> -n <name> bookinfo1 bookinfo2 " \
		"[ bookinfo3 ... ]"

	return 0
}

#
# Start doing real work
#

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

#
# Check arguments and if there are any SSABs set $foundSSAB and $ssabDir
#
	CheckArguments $* && CreateMetaXtocFile $colname $metadir $* ||
	{
		exitValue=1
	}
}

CleanUp
exit $exitValue
