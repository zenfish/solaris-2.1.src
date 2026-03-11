#!/bin/sh
#
# usage: smerge-update build-tree dev-tree dir file-name sid [sid ...]
#
# update the build SCCS tree with deltas from the development
# tree. prompts for CRT # and bug ID to reference if none specified yet.

prog=`basename $0`

if [ "$1" = "-DEBUG" ]; then
   debug=true
   shift
else
   debug=false
fi

build_tree=$1;		shift
dev_tree=$1;		shift
dir=$1;			shift
file=$1;		shift
sidlist=$*

excludelist=""

if [ -z "$build_tree" -o -z "$dev_tree" -o -z "$dir" -o -z "$file" -o -z "$sidlist" ]; then
	echo "usage: prog built_tree dev_tree dir file sid [sid ...]"
	exit 1
fi

if $debug;  then
   echo "build_tree = $build_tree"
   echo "dev_tree   = $dev_tree"
   echo "dir        = $dir"
   echo "file       = $file"
   echo "sid list   = $sidlist"
fi

set -k

# check out the last version from the build tree. go through the
# list of new SID's and present user with comments and optionally
# diff's. ask user to either exclude or update with SID.

cd $(build_tree)/$(dir)
sccs get -pk $(file) > ,$(file)

for sid in $(sidlist) ; do
    echo "checking SID $sid ..."

    if [ -z "$excludelist" ]; then
       xclude=""
    else
       xclude="-x${excludelist}"
    fi

    sccs prs -r$$sid $(dev_tree)/$(dir)/SCCS/s.$(file)

    notok=true
    while $notot ; do
	echo "(c)heckin, (d)iff, (e)xclude, (q)uit? [cdeq]: \c"
	read todo

	case "$todo" in
	    c)
	    	docheckin;
		;;
	    d)
	        dodiffs;
		;;
	    e)
	        doexcl



    sccs get -pk -r$sid $xclude $(dev_tree)/$(dir)/SCCS/s.$(file) \
	  > ,$(file).new

    # 

    sccs edit $(file)
    sccs get -pk -r$$sid $(dev_tree)/$(dir)/SCCS/s.$(file) > $(file)
    sccs prs -r$$sid $(dev_tree)/$(dir)/SCCS/s.$(file) |\
	 awk '     \
	      NR == 1 { tag = $$0 "\\"; incomments = 0; } \
	      /^COMMENTS:/ { \
			incomments = 1; \
			print "Original tag: " tag ;\
			next; \
		   } \
	      incomments == 1 { print $$0 "\\"; } \
	      END { print }  \
	 ' - | \
	 sccs delta $(file)
done


