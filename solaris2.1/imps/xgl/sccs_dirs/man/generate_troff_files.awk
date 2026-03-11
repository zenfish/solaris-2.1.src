# @(#)generate_troff_files.awk 1.7 92/06/22 SMI;
# output files which contain a complete man page; skip those which 
# have .so as the first line -- these are identified by using wc; files
# with < 4 lines are assumed to be .so's only.

BEGIN { print ".so man3/intro.3" >"xgl_troff_files" }
{
	if ($1 == 0) {
		print "Zero length file: ", $2 ;
	}
	else if ($2 != "total") {
		if ($2 == "man3/intro.3") {
		
		}
		else if ($1 > 3) {
			printf(".so %s\n", $2) >"xgl_troff_files";
		}
	}
}
END { print ".tm section 1: \\n%" >"xgl_troff_files" }
