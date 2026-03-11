#ident	"@(#)Menu.usr.rq.ch	1.3	92/07/14 SMI"       /* SVr4.0 1.2 */

menu="Choices" 
lifeterm=shortterm
multiselect=true
framemsg="MARK choices then press ENTER"

`set -l name_1="/tmp/lp.n1$VPID";
lpstat -o$ARG1 | tr -s " " " " | fmlcut -d' ' -f2 > $name_1;
if [ -s $name_1 ];
then
	echo "all" >> $name_1;
else
	echo "init=false";
	message -b "There are no print requests on this system";
	rm -f $name_1;
fi`

close=`rm -f $name_1;
	unset -l $name_1`

done=`getitems " "|set -l Form_Choice`close

`/usr/bin/sort -u $name_1 | regex '^(.*)$0$' 'name=$m0'`
