#ident	"@(#)classes.ch	1.3	92/07/14 SMI"       /* SVr4.0 1.1 */
menu=Classes

lifetime=shortterm

multiselect
init=`cocreate -i lpdata -R dests.ch -e "-EOT-" $SPOOLDIR/bin/lpdata -f $datafile`
done=CLOSE
close=`
	getitems "," | set -l x;
	echo $x | regex
	    ',all$'	'all'
	    '(.*)$0'	'$m0' |
	set -l Form_Choice;
	unset -l all -l x;
	codestroy -R dests.ch lpdata;
`

`
	cosend lpdata list_classes |
	regex '^(..*)$0'	'name="$m0"' && echo name=all | \
	    shell 'sort';
`
