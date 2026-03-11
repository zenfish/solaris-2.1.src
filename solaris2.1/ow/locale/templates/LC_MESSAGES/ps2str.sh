#!/bin/sh
USAGE="ps2str [-D domain] [-p path] file"
while getopts D:p: c
do
    case $c in
    D)	DOMAIN=$OPTARG;;
    p)	FILEPATH=$OPTARG/;;
    \?) echo $USAGE
        exit 2;;
    esac
done
shift `expr $OPTIND - 1`
if [ $# -ne 1 ]
then
	echo $USAGE
	exit 1
fi
FILE="$@"
DOMAIN=${DOMAIN:-"$@"}
awk ' BEGIN { 
                FS = "";
                instring = 0;   
            }

            {
                j = length($1);
                for (i=1;i<=j;i++)
                {
                    mchar = substr($1,i,1)
                    if (mchar == ")")
                    {
                       if (--instring)
                           printf("%s",mchar);
                       if (!instring)
                           printf("\"\n");
                    }
                    else if (mchar == "(") 
                    {
                        if (!instring)
                            printf("%d\t\"",NR);
                        if (instring++)
                            printf("%s",mchar);
                    }
                    else if (instring)
                    {
                        if (mchar == "\"")
                            printf("\\");
                        printf("%s",mchar);
                    }
                    else if (mchar == "%")
                    {
                        i=j+1;
                    }           
                }
            }
' $FILE |
	sort -u +1 |
	sort -n +0 | (		
		echo "#"
                echo "# @(#)ps2str.sh 1.2 92/09/18; SMI"
                echo "#"
		echo domain \"$DOMAIN\"
		awk '$0 !~ /^[0-9]*\t"[ \t]*"$/ {
			printf "#\n# \"%s\": line number: %d\n", FILE, $1
			$1 = ""
			printf "msgid%s\nmsgstr%s \n", $0, $0
		}' FILE=$FILE
	) >$FILEPATH$DOMAIN.po

exit 0
