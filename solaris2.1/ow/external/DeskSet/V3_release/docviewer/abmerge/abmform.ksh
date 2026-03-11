#! /bin/ksh

# @(#)abmform.ksh	1.3 10/31/91 Copyright 1991 Sun Microsystems, Inc.

#
# WARNING:
#	THIS A /bin/ksh SCRIPT, *NOT* A /bin/sh SCRIPT
#	THIS SCRIPT ASSUMES SUNOS 5.0
#

#
# This is a facility to merge multiple collections
#
#
# Merges a collection into a meta file
#
#
# abmform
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
integer exitValue=0
typeset	ablist
typeset metaab_dir
typeset metaab_name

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
# Get the list of bookinfo files from user
#
function GetABList
{
	integer	retValue=0
	typeset	status="NotDone"

	print "Enter the full path names of the bookinfo files one per line."
	print "Enter a carriage return to terminate the list"
	print

	while [ $retValue -eq 0 -a "$status" != "done" ]; do
		print -n "> "
		read bookinfo ||
		{
			retValue=1
			continue
		}

		if [ "X$bookinfo" = "X" ]; then
			status="done"
			continue
		fi

		ablist="$ablist $bookinfo"
	done

	return $retValue
}

function ConfirmMerge
{
	integer	retValue=0

	print "The list of bookinfo's to the AnswerBooks that are to" \
		"be merged is:"
	print
	print ${ablist[*]} | tr ' ' '\012'
	print

	if SaysYes "Okay to merge these"; then
		while [ "X$metaab_name" = "X" ]; do
			print -n "Please enter the name of" \
				"the merged AnswerBook: "

			read metaab_name ||
			{
				break
			}
		done

		while [ "X$metaab_dir" = "X" ]; do
			print "Please enter the full path of" \
				"the destination directory for the"
			
			print -n "merged AnswerBook: "

			read metaab_dir ||
			{
				break
			}
		done
	else
		retValue=1
	fi

	return $retValue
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
	integer	retValue=0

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
				retValue=0
				break
				;;
			[yn]*)
				retValue=1
				break
				;;
			*)
				print
				print "Please enter \"y\" or \"n\""
				answer=""
				;;
			esac
		else
			ErrPrint "ERROR - executing \"read\". Please, run" \
				"this is in an interactive shell."
			retValue=2
			break
		fi
	done

	return $retValue		
}

(($exitValue == 0)) && GetABList && ConfirmMerge && \
	abmerge -m $metaab_dir -n $metaab_name $ablist ||
{
		exitValue=1
}

exit $exitValue
