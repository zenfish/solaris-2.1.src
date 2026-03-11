# @(#) AdobeMap.awk 23.3 92/05/06
# Copyright (c) 1989 by Sun Microsystems, Inc.

BEGIN	{ max = 0 }
	{ if ($2 > max) max = $2;
	  tbl[$2] = $1; }
END	{ for (i = 0; i<=max; i++)
	      if (tbl[i] == "") print "/.notdef"
	      else printf "/%s\n", tbl[i] }
