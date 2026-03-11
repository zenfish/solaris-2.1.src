#! /bin/sh
# @(#)libsys.sh 1.3 92/03/31 Copyright (c) 1990 Sun Microsystems, Inc.
# Stub library for programmer's interface to libsys.  Used  
# to satisfy ld processing, and serves as a precedence place-holder 
# at execution-time.  If these routines are actually called, it is 
# considered a program-terminating error -- the dynamic linker has 
# gotten very confused.
awk '
BEGIN {
	printf("#include <math.h>\n");
	printf("static char error[]=\": stub interception failed\\n\";\n");
}
/.*/ {
	if ($2 == "1") {
		printf("#pragma weak %s = _%s\n", $3, $3);
		flag = "_";
	} else
		flag = "";
	if ($1 == "f") {
		printf("void *\n%s%s()\n", flag, $3);
		printf("{\n\n\twrite(2, \"%s\", %d);\n", $3, length($3)+1);
		printf("\twrite(2, error, 28);\n");
		printf("\tabort();\n\t/*NOTREACHED*/\n}\n\n");
	} else {
		if ($4 == "1")
			printf("%s %s%s %s %s\n\n", $5, flag, $3, $6, $7);
		else if ($4 == "2")
			printf("%s %s %s%s %s %s\n\n", $5, $6, flag, $3, $7, $8);
		else if ($4 == "3")
			printf("%s %s %s%s%s %s %s    %s\n\n", $5, $6, flag, $3, $7, $8, $9, $10);
	}
}
' libsys.list >libsys.c
awk '
BEGIN {
	printf("\t.file\t\"libsyss.s\"\n\t.section\t\".text\"\n");
}
/.*/ {
	printf("\t.global\t%s\n%s:\n\tt 5\n\t.type\t%s,#function\n\t.size\t%s,.-%s\n", $0, $0, $0, $0, $0);
}
' libsyss.list >libsyss.s
