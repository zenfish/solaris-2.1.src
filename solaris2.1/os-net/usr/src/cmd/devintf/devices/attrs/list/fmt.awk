#ident	"@(#)fmt.awk	1.3	92/07/14 SMI"       /* SVr4.0 1.1 */
/^[^']+=/	{
	FS = "=" ;
	attr = $1 ;
	fill = "" ;
	for (i = length($1) ; i < 15 ; i++) fill = fill" " ;
}
/^[^']+=/  	{ print $1fill$2 } ;
/^[^=]*'/	{ print "               "$0 } ;
