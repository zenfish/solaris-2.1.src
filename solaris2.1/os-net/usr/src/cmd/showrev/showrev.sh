#!/bin/sh
#
#ident	"@(#)showrev.sh	1.2	92/07/14 SMI" /* From SunOS-4.1.1 1.7 */ 

# showrev - tells things about this system for user reporting a bug
#
# use absolute paths - the system/PATH may be hosed!
#


# check to see if the directory is a symbolic link to other directory
# if yes, we need to go to that real directory to find the file
#
check_dir_to_dir_symlink()
{
this_path_in_PATH=$real_path
current_dir=`/usr/bin/dirname $real_path`
perm=`/usr/bin/ls -ld $real_path|(read perm w2 w3 w4 w5 w6 w7 w8 w9 w10 link;/usr/bin/echo $perm)`
link=`/usr/bin/ls -ld $real_path|(read perm w2 w3 w4 w5 w6 w7 w8 w9 w10 link;/usr/bin/echo $link)`
case $perm in
  l*) symlink=yes
      dir_to_dir_link=yes
      case $link in
        /*) real_path=$link;; 
         *) real_path=$current_dir/${link} # relative to current_dir
            case $real_path in
              //*) real_path=`/usr/bin/echo $real_path|/usr/bin/tr -s '/'`;;
            esac;;
      esac 
      /usr/bin/echo "     \"$this_path_in_PATH\" Symbolic link to $real_path"
      keep_tracing_the_path=yes
      for p in $all_paths
      do
	if [ $real_path = "$p" ]; then
		keep_tracing_the_path=no
	fi
      done
      if [ $keep_tracing_the_path = "yes" ]; then
		check_dir_to_dir_symlink
      fi;;
  *) dir_to_dir_link=no
     check_file_to_file_symlink
esac
}

# check to see if the file is a symbolic link to other file.
# if yes, we need to find out if the real file is existing
#
check_file_to_file_symlink()
{
this_path_in_PATH=$real_path
current_dir=$real_path
perm=`/usr/bin/ls -ld $real_path/$file|(read perm w2 w3 w4 w5 w6 w7 w8 w9 w10 link;/usr/bin/echo $perm)`
link=`/usr/bin/ls -ld $real_path/$file|(read perm w2 w3 w4 w5 w6 w7 w8 w9 w10 link;/usr/bin/echo $link)`
case $perm in
  l*) symlink=yes
      case $link in
        /*) real_path=`/usr/bin/dirname $link`
	    file=`/usr/bin/basename $link`
            check_dir_to_dir_symlink;;
         *) real_path=`/usr/bin/dirname $current_dir/$link` # relative to current_\dir
	    file=`/usr/bin/basename $link`
            case $real_path in
              //*) real_path=`/usr/bin/echo $real_path|/usr/bin/tr -s '/'`;;
            esac;;
      esac
      /usr/bin/echo "     \"$this_path_in_PATH/$file\" Symbolic link to $link"
      check_dir_to_dir_symlink;;
   *) all_real_pathnames="${all_real_pathnames} ${real_path}/${file}";;
esac
}


# to find a file
#
findfile()
{
if [ -f $this_path_in_PATH/$file ]; then
	case $symlink in
		yes) ;;  # doesn't count found yet, need to follow links
		no) /usr/bin/echo
 		    /usr/bin/echo "* -- \"$file\" found in \"$this_path_in_PATH\" --";;
	esac
	real_path=$this_path_in_PATH
	check_dir_to_dir_symlink
	if [ -f $real_path/$file ]; then
		found_in_the_path="yes"
	fi
fi
}

# this function tells things about this system
#
general_sys_rev_info()
{
hostname=`/usr/bin/uname -n`
/usr/bin/echo
/usr/bin/echo "* Hostname: \"${hostname}\""
# check to see if set, check against /etc/hosts
# note: [ 	] contains a space and a tab
/bin/egrep "([ 	]${hostname}[ 	])|([ 	]${hostname}\$)" /etc/hosts > /dev/null
if [ $? -ne 0 ]; then
	/usr/bin/echo  "ERROR: the hostname doesn't match with /etc/hosts"
fi
#??? need to find out the equivalent of /usr/ucb/hostid later
/usr/bin/echo "* Hostid: `/usr/ucb/hostid`"
#
/usr/bin/echo "* Kernel Arch: \"`/usr/bin/uname -m`\""
#??? need to find out the equivalent of /usr/ucb/arch for application
#    arch
/usr/bin/echo "* Application Arch: \"`/usr/ucb/arch`\""
kline=`/bin/strings /unix | /bin/grep SunOS |
	# result of "grep SunOS" could be more than one lines
	while read x;
	do
		if [ "x${x}x" != "xSunOSx" ]; then
			/usr/bin/echo $x
		fi
	done`
/usr/bin/echo "* Kernel Revision:"
/usr/bin/echo "  $kline"
/usr/bin/echo "* Release: `/usr/bin/uname -r`"
}

print_info()
{
/usr/bin/echo "     a) Library information:"
/usr/bin/echo "`/usr/bin/ldd ${real_path_dir}/${real_path_file}`"
#??? left blank for the moment. need to find out the equivalent of 
#    /usr/ucb/what
/usr/bin/echo "     b) Sccs Id:"
w1=`/usr/bin/ls -ldg ${real_path_dir}/${real_path_file} | (read w1 w2 w3 w4 junk; /usr/bin/echo $w1)`
w2=`/usr/bin/ls -ldg ${real_path_dir}/${real_path_file} | (read w1 w2 w3 w4 junk; /usr/bin/echo $w2)`
w3=`/usr/bin/ls -ldg ${real_path_dir}/${real_path_file} | (read w1 w2 w3 w4 junk; /usr/bin/echo $w3)`
w4=`/usr/bin/ls -ldg ${real_path_dir}/${real_path_file} | (read w1 w2 w3 w4 junk; /usr/bin/echo $w4)`
/usr/bin/echo "     c) Permission: $w1 $w2 $w3 $w4"
/usr/bin/echo "     d) Sum: `/usr/bin/sum ${real_path_dir}/${real_path_file}`"
/usr/bin/echo
}

# this function tells things about a command which is given as
# an argument of showrev
#
command_rev_info()
{
all_paths=`/usr/bin/echo $PATH | /usr/bin/tr ':' ' '`
found=no
found_no=0
file=$1
for this_path_in_PATH in $all_paths
do 
      found_in_the_path=no
      symlink=no
      file=$1
      findfile 
      case $found_in_the_path in
        yes) found=yes;;
         no) if test $symlink = yes
               then /usr/bin/echo "$file doesn't exist in point to path"
             fi;;
      esac
done
case $found in
	no) /usr/bin/echo " \"$file\" is not found";;
	yes) path_printed=""
	     for path in $all_real_pathnames
	     do
	     if [ "$path" != "$path_printed" ]; then
		/usr/bin/echo
		/usr/bin/echo "     $path"
		real_path_dir=`/usr/bin/dirname $path`
		real_path_file=`/usr/bin/basename $path`
		print_info
		path_printed=$path
	     fi
	     done;;
esac
/usr/bin/echo
if [ "`/usr/bin/echo $LD_LIBRARY_PATH`" = "" ]; then
	/usr/bin/echo "* LD_LIBRARY_PATH not set"
else	/usr/bin/echo "* LD_LIBRARY_PATH is: "
	/usr/bin/echo $LD_LIBRARY_PATH
fi
/usr/bin/echo
/usr/bin/echo "* Path is: "
/usr/bin/echo $PATH
}

# this function print out all patches
#
patches_info()
{
/usr/bin/echo
/usr/bin/echo "* Patch:"
#for i in /etc/install/patch*; 
#do
#       if [ -f ${i} ]; then
#               /usr/bin/cat $i
#       else
#               /usr/bin/echo "  No patch information found."
#       fi
#done
}

all_sys_info()
{
general_sys_rev_info
# XXX to be filled in with Openwindows information
/usr/bin/echo "* OpenWindows:"
patches_info
}

#===================== MAIN ======================
/usr/bin/echo
/usr/bin/echo "*******************************************************"

#
flag_set=0
aflag=0
cflag=0
pflag=0
#
# parse options
while getopts apc: c
do
	case $c in
	  p) pflag=1
	     flag_set=1;;
	  c) cflag=1
	     flag_set=1
	     c_arg=$OPTARG;;
	  a) aflag=1
	     flag_set=1;;
	 \?) /usr/bin/echo "usage: showrev [ -a ] [ -p ] [ [ -c ] command ]"
	     exit 1
	esac
done
shift `expr $OPTIND - 1`
arg=$1
#
# when no flags are set
if [ $flag_set -eq 0 ]; then
	if [ "$arg" = "" ]; then
		general_sys_rev_info
	else	command_rev_info $arg
	fi
fi
#
if [ $aflag -eq 1 ]; then
	all_sys_info
fi
#
if [ $pflag -eq 1 ]; then
	patches_info
fi
#
if [ $cflag -eq 1 ]; then
	command_rev_info $c_arg
fi
/usr/bin/echo
/usr/bin/echo "*******************************************************"
