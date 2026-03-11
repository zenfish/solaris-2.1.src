
static char     sccsid[] = "@(#)prp.c 1.6 8/14/92 Copyright 1984 Sun Micro";

#include <stdio.h>
#include <sys/time.h>
#include "sdrtns.h"                     /* sundiag standard include file */
#include "../../../lib/include/libonline.h"
#include "brd_dscp.h"

#define PRMISION	4
#define	PROMNEXT	5
#define	NOPROPTY	6

#define	NPROCSER	10

extern unsigned *get_prp();

extern BIT_DESCRIPTION board[];
extern BIT_DESCRIPTION drg_group[], scp_group[];
extern BIT_DESCRIPTION badpage[];


char 	*test_usage_msg = "" ;
char 	*routine_msg = "" ;
unsigned *prp_buf ;
char	msgbufr[200];
FILE	*prp_fp = (FILE *)NULL ;

main(argc,argv)
int argc;
char *argv[];
{
	int i, j, flg ;
	unsigned *brd, *grp, *simm ;
	int process_prp_args(), routine_usage();

	test_init(argc,argv,process_prp_args,routine_usage,test_usage_msg);
	device_name = "openprom" ;
	if ( (i=prp_avail()) < 0 )
	{
	    switch(i)
	    {
	    case -1 :
	    	printf("Fail open /dev/openprom\n");
		break;
	    case -2 :
	    	printf("Fail ioctl(OPROMNEXT)\n");
		break;
	    case -3 :
	    	printf("no 'system-report' property in OBP\n");
		break;
	    }
	    exit(-1);
	}
	prp_buf = get_prp();
	if ( exec_by_sundiag == TRUE )
	{
	    char host[80];
	    struct timeval tv;
	    struct tm *tp ;

	    if ( (prp_fp=fopen("/var/adm/sundiaglog/sundiag.prp","a")) == NULL)
	    {
		perror("Open sundiag.prp");
		exit(-1);
	    }
	    write_log("\n\n");
	    gettimeofday(&tv,(struct timezone *)0);
	    gethostname(host,80);
	    tp = localtime(&tv.tv_sec);
	    sprintf(msgbufr,"*** %02d/%02d/%02d %02d:%02d:%02d SunDiag POST report: %s ***\n",
		(tp->tm_mon + 1),tp->tm_mday, tp->tm_year,
		tp->tm_hour, tp->tm_min, tp->tm_sec,host);
	    write_log(msgbufr);
	}
	brd = prp_buf ;
	grp = prp_buf + NPROCSER ;
	simm = grp + NPROCSER ;

	write_log("\nSystem report:\n");
	for ( i=0; i < NPROCSER ; i++)
	{
	    flg = 0 ;
	    sprintf(msgbufr,"\nSystem board %d:\n",i);
	    write_log(msgbufr);
	    if ( board_present(*brd) ) {
	    	flg += report(*brd,board) ;
	    	if ( isdragon(*brd) )
	    	    flg += report(*grp,drg_group);
	    	else
	    	    flg += report(*grp,scp_group);

	    	for ( j=0; j<4; j++) {
		    if ( *simm )
	    	    	flg += print_bad_page(*brd,j,*simm);
		    simm++;
		}
		if ( flg == 0 )
		    write_log("\tpassed\n");
	    }
	    else
	    {
		write_log("\tnot present\n");
		simm += 4 ;
	    }
	    brd++;
	    grp++;
	}
	if ( prp_fp ) fclose(prp_fp);
}

process_prp_args(argv,arrcount)
char 	*argv[];
int	arrcount;
{
	return(TRUE) ;
}

routine_usage()
{
    printf(routine_msg);
}


clean_up()
{
}

write_log(msg)
char *msg ;
{
	if ( exec_by_sundiag == TRUE )
	    fprintf(prp_fp,"%s",msg);
	else
	    printf("%s",msg);
}
