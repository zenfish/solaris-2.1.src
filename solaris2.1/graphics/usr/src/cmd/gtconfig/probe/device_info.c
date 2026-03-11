/*
 ***********************************************************************
 *
 * @(#)device_info.c 1.1 9/30/92 14:19:10
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 * Comment:
 *   This program uses the Solaris 2.0 command prtconf (print configuration)
 *   which is used to tell if the gt device exists on the host machine.
 *   Former versions of the program used the SunOS 4.X devinfo comand.
 *   The prtconf command has a bug.  It does not correctly report the
 *   address where the gt lives.  This address was used to map the gt into
 *   virtual address space.  In lieu of this, we have to ask the user which
 *   slot the gt is in.
 *
 *
 * REVISION HISTORY
 *
 * 03/31/91	Roger Pham	Originated
 * 09/09/92     Paul Pantera	Conversion to SVR4
 *
 ***********************************************************************
 */
#include "gtprobe.h"
#include "errmsg.h"

#define LOG_FILE	"/tmp/prtconf.log"
#define FOR_WRITE	"w+"
#define SYS_CALL	"/etc/prtconf -v > /tmp/prtconf.log"
#define LINE_LENGTH	100
#define DEBUG

long int get_number(fp)
FILE *fp;
{
    char c;
    long int val = 0;

    while(((c = fgetc(fp)) >= '0') && (c <= '9'))
    {
        val <<= 4;
        val += (c - '0');
    }
    return val;
}

device_info (sbus)
SBus *sbus;
{
    FILE *fp;
    char line1[LINE_LENGTH], line2[LINE_LENGTH], line3[LINE_LENGTH];
    long int type, address, size;
    extern int found_gt;

    sbus -> slot1 = 0;
    sbus -> slot2 = 0;
    sbus -> slot3 = 0;

    printf("Scanning for devices. . .\n\n");

    fp = fopen (LOG_FILE, FOR_WRITE);
    if (fp == NULL) program_abort (LOG_ERROR);

    system (SYS_CALL);

    rewind (fp);

    /* The algorith used here is as follows:  The file is traversed
       one line at a time.  It buffers three lines.  If the adress
       of one of the s-bus slots is found (in the third line) then
       the name of the device will be in the first line. */
    while (!feof(fp))
    {
        strcpy(line1,line2);
        strcpy(line2,line3);
        fgets(line3, LINE_LENGTH, fp);
        if (string_match(line3, "0xfa000000"))
        {
            node_print(line1, 1, &(sbus->slot1));
            strcpy(sbus->device1, line1);
        }
        else if (string_match(line3, "0xfc000000"))
        {
            node_print(line1, 2, &(sbus->slot2));
            strcpy(sbus->device2, line1);
        }
        else if (string_match(line3, "0xfe000000"))
        {
            node_print(line1, 3, &(sbus->slot3));
            strcpy(sbus->device3, line1);
        }
        else if (string_match(line1, " gt, "))
        {
            /* If the program gets here, then it is because prtconf reported
               0x0 for the address of the gt, which is wrong.  This is a bug
               in prtconf in mars 2.0 alpha 3.0 */
            printf("The GT device was found but I cannot determine the slot number.\n");
            found_gt = TRUE;
        }
    }
}

/* return a match status if there is a string s2 in string s1 */
/* If true, s1 is changed to the beginning of the embedded string */
string_match (s1, s2)
char *s1, *s2;
{
    unsigned char i, j;
    unsigned char ls1, ls2;
    char *ss2;

	ls1 = strlen (s1);			/* determine the lengths */
	ls2 = strlen (s2);

	for (i = 0; i < ls1; i++) {
	    ss2  = s2;
	    if (*s1 == *ss2) {			/* if 1 char matches */
		for (j = 1; j < ls2; j++) {	/* proceed w/ the rest */
		    ++s1;
		    ++ss2;
		    if (*s1 == *ss2) {}		/* continue if matches */
		    else break;			/* break if mismatched */
		}
		if (j == ls2) return (1);	/* all s2 was matched */
	    }
	    else s1++;				/* proceed w/ the next char */
	}

	return (0);				/* the search failed */
}

/*
 *	This module prints out the node name which is quoted in the string.
 *	There is 1 requirement, that is the input string has to be in this
 *	format: 	Node 'cgsix', unit #0
 */
node_print (s1, slot, sbus)
char *s1;
int slot;
int *sbus;		/* notice it is not a structure here */
{
    char *s3 = s1, dev[32];

    if (string_match(s3, " gt,")) *sbus = 0;
    else *sbus = 1;

    sscanf(s1, " %s", dev);
    dev[strlen(dev)-1] = '\0'; /* Lose the comma */
    strcpy(s1, dev);
    printf ("A '%s' device is found in SBus slot %d \n", s1, slot);
}

/* allow reasonable program aborting */
program_abort (s1)
char *s1;
{
	printf ("\nFATAL ERROR:\n%s\n", s1);
	exit (1);
}
