#!/bin/sh

#
# @(#)mkbookinfo.sh	1.3 92/01/27 Copyright 1991 Sun Microsystems, Inc.
#

#
# Create a new bookinfo file from existing.
#
# Usage: mkbookinfo -a answerbook_id [-l list_of_books] [-f bookinfo_file]
#


#
# TODO:
#	- Work on prompt, err msg text
#	- Fill in Help messages
#

#
# Common utilities
#
Error()		{ echo "$PROG: error: $*"; }
ErrorExit()	{ Error "$*"; exit 1; }
Warning()	{ echo "$PROG: warning: $*"; }
Status()	{ echo "===== $PROG: $*"; }
Usage()		{ echo "usage: $PROG: $USAGE"; }
ReturnToCont()	{ echo ""; echoNR "Hit RETURN to continue: "; read junk; }


#
# Variables
#
ABID=
ABNAME=
NEWBOOKINFO=${BOOKINFO:-./bookinfo}
NEWBOOKINFO=$NEWBOOKINFO.new
BOOKLISTFILE=
BOOKLIST=

CURR_TOCPATH=		# current table of contents path
CURR_PSPATH=		# current PostScript path
CURR_SEARCHPATH=	# current search index path
CURR_TITLE=		# current value of title field

USAGE="-a answerbook_id [-f bookinfo_file] [-l list_of_books]"
PROG=`echo $0 | sed -e 's,.*/,,g'`
TMPFILE=/tmp/$PROG$$


echoNR()
{
	if [ "$OSVERSION" -ge 5.0 ] ; then
		echo "$*" "\c"
	else
		echo -n "$*"
	fi
}


#
# Get values of bookinfo fields using 'bookinfo(1)'.
#
GetValues()
{
	CURR_TOCPATH=`   bookinfo -a $ABID -f tocpath    $ABID`
	CURR_PSPATH=`    bookinfo -a $ABID -f pspath     $ABID`
	CURR_SEARCHPATH=`bookinfo -a $ABID -f searchpath $ABID`
	CURR_TITLE=`     bookinfo -a $ABID -f title      $ABID`
}

#
# Verify values of bookinfo fields using 'bookinfo(1)'.
#
VerifyValues()
{
	#
	# Save current BOOKINFO value
	#
	SAVEBOOKINFO=${BOOKINFO:="notset"}

	#
	# Write bookinfo to temporary file.
	#
	rm -f $TMPFILE
	WriteBookinfo $TMPFILE
	BOOKINFO=$TMPFILE ; export BOOKINFO

	#
	# Perform the verification using 'bookinfo'.
	#
	echo ""
	echo "Verifying current bookinfo fields"

	bookinfo -a $ABID -c $ABID
	if [ $? -ne 0 ] ; then
		echo "Some problems were detected."
		status=1
	else
		echo "Verification ok - no problems detected."
		status=0
	fi

	#
	# Restore BOOKINFO value
	#
	if [ "$SAVEBOOKINFO" = "notset" ] ; then
		unset BOOKINFO
	else
		BOOKINFO=$SAVEBOOKINFO; export BOOKINFO
	fi

	ReturnToCont

	return $status
}

#
# Create new bookinfo file.
#
CreateBookinfo()
{
	echo "Enter bookinfo file name, or RETURN to use default [$NEWBOOKINFO]"
	echoNR "File name: "

	read file

	if [ "$file" = "" ] ; then
		file=$NEWBOOKINFO
	fi

	if [ -f $file ] ; then
		echo "File already exists: $file"
		AnswerIsYes "Overwrite the existing file? " ||
			return 1

	fi

	WriteBookinfo $file  &&  NEWBOOKINFO=$file
	status=$?

	ReturnToCont

	return $status
}


#
# Write out new bookinfo file using current field values.
# $1 is path name of bookinfo file.
#
WriteBookinfo()
{
	file=$1

	cp /dev/null $file || return 1

	if [ "$CURR_TOCPATH" = "$CURR_PSPATH" ] ; then
		pspath=""
	else
		pspath=$CURR_PSPATH
	fi

	for book in $BOOKLIST
	do
		ENTRY="$book":"$CURR_TOCPATH":"$pspath":
		if [ $book = $ABID ] ; then
			ENTRY="$ENTRY$CURR_SEARCHPATH"
		fi
		ENTRY="$ENTRY":"$CURR_TITLE"

		echo "$ENTRY" >> $file
	done

	return 0
}

#
# Modify TOC path.
#
ModifyTOCPath()
{
	cat <<-__EOF__
	Specify the full pathname of the directory containing the
	TOC database (*.dir and *.pag files) for each book in the
	$ABNAME.

	Current TOC path is $CURR_TOCPATH
	__EOF__

	echoNR "Enter new TOC path: "
	read newval

	if [ "$newval" = "" ] ; then
		newval=$CURR_TOCPATH
	fi

	CURR_TOCPATH=$newval

	ReturnToCont
}

#
# Modify PS path.
#
ModifyPSPath()
{
	cat <<-__EOF__
	Specify the full pathname of the directory containing the
	PostScript directory for each book in the $ABNAME.

	Current PostScript path is $CURR_PSPATH
	__EOF__

	echoNR "Enter new PostScript path: "
	read newval

	if [ "$newval" = "" ] ; then
		newval=$CURR_PSPATH
	fi

	CURR_PSPATH=$newval

	ReturnToCont
}

#
# Modify Search path.
#
ModifySearchPath()
{
	cat <<-__EOF__
	Specify the path of the $ABNAME search index.

	The search path should look like:

	        search_directory_name/$ABID

	where "search_directory_name" is the full path name of the directory
	containing the search index files for the $ABNAME.

	Current Search path is $CURR_SEARCHPATH
	__EOF__

	echoNR "Enter new Search path: "
	read newval

	if [ "$newval" = "" ] ; then
		newval=$CURR_SEARCHPATH
	fi

	CURR_SEARCHPATH=$newval


	ReturnToCont
}

#
# Modify title.
#
ModifyTitle()
{
	cat <<-__EOF__
	Specify the title of the $ABNAME.
	This string is used to identify the AnswerBook, and will appear in the
	footer of the Navigator window and other places.

	Current title is $CURR_TITLE
	__EOF__

	echoNR "Enter new title: "
	read newval

	if [ "$newval" = "" ] ; then
		newval=$CURR_TITLE
	fi

	CURR_TITLE=$newval

	ReturnToCont
}

#
# Provide info on what we're trying to do here.
#
DoMainHelp()
{
	clear

	cat <<-__EOF__ | more
	A bookinfo file contains all configuration information
	for each book in an AnswerBook, such as the System Software AnswerBook.
	This information is used by all the AnswerBook applications
	and utilities, such as "navigator", "docviewer", and "viewman".

	'$PROG' allows you to modify this configuration information
	and create a new bookinfo file with this updated information.

	$PROG's initial screen displays the current values of the four
	bookinfo fields (TOC path, PostScript path, Search path, and Title)
	and a menu of choices:

	        Modify current values
	                takes you through the process of modifying the values
	                of the four bookinfo fields.  A "Help" option explains
	                in detail the purpose of each of the fields.

	        Verify current values
	                takes the current bookinfo values, creates a temporary
	                bookinfo file, and performs a configuration verification
	                on that file using the 'bookinfo' utility.  See the
	                bookinfo(1) man page for details.

	        Create new bookinfo file
	                creates a new bookinfo file using the current bookinfo
	                field values.  To have the AnswerBook programs use
	                this bookinfo file, just set the BOOKINFO environment
	                variable to the full pathname of the file.

	        Help
	                displays this message.

	        Quit
	                exits this program.

	For more information, see "Installing the Sun System Software AnswerBook"
	and/or the bookinfo(5) man page.
	__EOF__

	ReturnToCont
}

#
# Provide info on 'modify' stuff.
#
DoModifyHelp()
{
	clear

	cat <<-__EOF__ | more
	A bookinfo file consists of one line, or "entry" per book
	in an AnswerBook.  Each entry has five fields:

	    book_id     is the unique name assigned to this book by its author.

	    TOC path    is the full path name of the directory containing
	                the Table of Contents (TOC) database for this book.
	                The TOC database for book 'book_id' consists of
	                two files named "book_id.dir" and "book_id.pag".

	    PostScript path
	                is the full path name of the directory containing
	                the PostScript directory for this book.  The name of
	                a book's PostScript directory is the same as its
	                book_id.

	    Search path is the path name of the search index for the
	                entire AnswerBook.  Because there is only
	                one search index for any given AnswerBook, the
	                contents of this field are ignored in every bookinfo
	                entry except the AnswerBook entry.

	    Title       is a comment field that typically contains version
	                information for a given AnswerBook.
	                The contents of this field are displayed by the
	                navigator and docviewer.
		
	NOTE:   If AnswerBook is being used in a network environment, it is
	        very important that the pathnames specified in these bookinfo
	        fields exactly match the corresponding pathnames on the local
	        system of each  AnswerBook user in the network.  For instance,
	        if the TOC path field is

	                /usr/AnswerBook

	        then each AnswerBook user must have the disk partition
	        containing the AnswerBook TOC databases mounted on
	        "/usr/AnswerBook" on their local system.  Otherwise, the
	        AnswerBook programs will not be able to locate the TOC databases.

	        If it is not feasible to require all AnswerBook users to mount
	        AnswerBook partitions in the same way, you can use environment
	        variables.  For instance, you could set the value of the
	        TOC path field to

	                \$TOCPATH

	        and then have each user explicitly set the TOCPATH environment
	        variable to match the location of the TOC directory partition
	        on their local system.  If you use environment variables in
	        this way, be sure to tell all AnswerBook users to set them
	        properly to insure that AnswerBook functions correctly.


	NOTE:   This utility assumes that the TOC databases for all books
	        in an AnswerBook reside in the same directory, and that all
	        PostScript directories also reside together (though possibly
	        in a different directory than the TOC databases).
	        These assumptions should hold true for your site assuming you
	        followed the normal AnswerBook installation procedure.
	__EOF__

	ReturnToCont
}

#
# Exit program.
#
Quit()
{
	rm -f $TMPFILE
	exit 0
}

#
#
#
AnswerIsYes()
{
	prompt=$1

	while true ; do
		echoNR "CR_CHAR"
		read answer
		case $answer in
		[Yy]es|[Yy])		return 0;;
		[Nn]o|[Nn])		return 1;;
		*)			echo "Please respond 'yes' or 'no'"
		esac
	done
}

#
# Display "modify" menu
#
ModifyMenu()
{
	clear

	cat <<-__EOF__
	Select bookinfo field to modify:
	==================================
	1) TOC Path:        $CURR_TOCPATH
	2) PostScript Path: $CURR_PSPATH
	3) Search Path:     $CURR_SEARCHPATH
	4) Title comment:   $CURR_TITLE
	
	H) Help
	Q) Quit - return to main menu
	__EOF__


	while true ; do
		echo ""
		echoNR "Please enter selection: "
		read response
		echo ""
		case "$response" in
		1|TOC*|toc*)		ModifyTOCPath;		break;;
		2|[Pp]|[Pp]ost*)	ModifyPSPath;		break;;
		3|[Ss]|[Ss]earch*)	ModifySearchPath;	break;;
		4|[Tt]itle*)		ModifyTitle;		break;;
		[Hh]|[Hh]elp|\?)	DoModifyHelp;		break;;
		[Qq]|[Qq]uit)		return 1;;
		*)		echo "Unknown selection: $response";;
		esac
	done

	return 0
}

#
# Display main menu
#
MainMenu()
{
	clear

	cat <<-__EOF__
	Current values of bookinfo fields:
	==================================
	TOC Path:        $CURR_TOCPATH
	PostScript Path: $CURR_PSPATH
	Search Path:     $CURR_SEARCHPATH
	Title comment:   $CURR_TITLE


	What would you like to do?

	        1) Modify current values
	        2) Verify current values
	        3) Create new bookinfo file using current values

	        H) Help
	        Q) Quit
	__EOF__

	while true ; do
		echo ""
		echoNR "Please enter selection: "
		read response
		case $response in
		1|[Mm]|[Mm]odify*)	while ModifyMenu;do true;done;break;;
		2|[Vv]|[Vv]erify*)	VerifyValues;		break;;
		3|[Cc]|[Cc]reate*)	CreateBookinfo;		break;;
		[Hh]|[Hh]elp|\?)	DoMainHelp;		break;;
		[Qq]|[Qq]uit)		Quit;			break;;
		*)		echo "Unknown selection: $response";;
		esac
	done
}


#
# Perform initial setup.
#
Initialize()
{
	trap Quit 1 2 3 15
	OSVERSION=`uname -r`

	#
	# Verify that either book list file or bookinfo files exist,
	# that it contains an entry for the AnswerBook ($ABID).
	# Extract list of books into $BOOKLIST.
	#
	if [ "$BOOKLISTFILE" != "" ] ; then
		if [ ! -r $BOOKLISTFILE ] ; then
			ErrorExit "can't access book list file: $BOOKLISTFILE"
		fi
		grep -s $ABID $BOOKLISTFILE	||
			ErrorExit "AnswerBook entry '$ABID' missing from book list file '$BOOKLISTFILE'"
		BOOKLIST=`cat $BOOKLISTFILE | grep -v '^#' | grep -v '^$'`

	else
		bookinfo -a $ABID -f id $ABID > /dev/null	||
			exit 2
		GetValues
		BOOKLIST=`bookinfo -a $ABID -l`
	fi

	if [ "$ABID" = "syssoft_ab" ] ; then
		ABNAME="System Software AnswerBook"
	else
		ABNAME="AnswerBook"
	fi
}


#
# Do the Bookinfo Thing.
#


#
# Parse command line args: [-l list_file] -a answerbook_id [-f bookinfo_file]
#
while getopts "a:l:f:" c
do
	case $c in
	a)  ABID=$OPTARG;				;;
	l)  BOOKLISTFILE=$OPTARG			;;
	f)  BOOKINFO=$OPTARG; export BOOKINFO		;;
	\?) Usage; exit 2				;;
	esac
done
shift `expr $OPTIND - 1`

if [ ${ABID:-"notset"} = "notset" ] ; then
	Usage
	exit 2
fi

Initialize


while true; do
	MainMenu
done

exit 0
