#ident "@(#)MakeNameSpace.c	1.2 91/07/12 libX11 SMI"

/*
 *         Copyright (C) 1991  Sun Microsystems, Inc
 *                   All rights reserved.
 *           Notice of copyright on this source code
 *           product does not indicate publication.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
 * the U.S. Government is subject to restrictions as set forth 
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
 * and FAR 52.227-19 (c) (June 1987).
 *
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California 94043
 */

#include <stdio.h> 
#include <fcntl.h>

struct _hashnames {
	char key[2];
	char value[30];
} NameSpace[1000];

char Let1[52] = {'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p','q','r',
				's','t','u','v','w','x','y','z','A','B','C','D','E','F','G','H','I','J', 
				'K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z'};
char Let2[62] = {'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p','q','r',
				's','t','u','v','w','x','y','z','A','B','C','D','E','F','G','H','I','J', 
				'K','L','M','N','O','P','Q','R','S','T','U','V','W','X','Y','Z','1',
				'2','3','4','5','6','7','8','9','0'};
int TotFuncs;

AssignKeys()
{
	int i;
	int ind1, ind2=0;

	for(i=0;i<TotFuncs;i++) {
		ind1 = i / 52;
		NameSpace[i].key[0] = Let1[ind1];
		NameSpace[i].key[1] = Let2[ind2];
		ind2 = (ind2 < 61) ? ind2+1 : 0;
	}
}

main()
{
	FILE *fd;
	int outfd;
	int i;
	char line[40];

	fd = fopen("CFiles","r");
	if (fd == (FILE *)0) {
		printf("Cannot open: >CFiles<\n");
		exit(1);	
	}
	while (!feof(fd)) 
		fscanf(fd,"%s",NameSpace[i++].value);
	TotFuncs = i;
	AssignKeys();

	if ((outfd = open("NameSpace",O_CREAT|O_WRONLY, 0660)) == -1) {
		printf("Cannot open NameSpace file\n");
		exit(1);
	}
	write(outfd,(char *)NameSpace, sizeof(NameSpace[0])*1000);
	write(outfd, (char *)&TotFuncs, sizeof(int));
	exit(0);
}	
