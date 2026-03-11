
static char     sccsid[] = "@(#)bad_simm.c 1.2 8/14/92 Copyright 1984 Sun Micro";

extern unsigned char syndrome_table[] ;
extern char dr_00_syndrome[][10] ;
extern char dr_01_syndrome[][10] ;
extern char dr_10_syndrome[][10] ;
extern char dr_11_syndrome[][10] ;
extern char dr_01_syndrome[][10] ;
extern char sc_0_syndrome[][10] ;
extern char sc_1_syndrome[][10] ;
extern char sc_2_syndrome[][10] ;
extern char sc_3_syndrome[][10] ;
extern char *syndrome_strs[] ;
extern char msgbufr[];


/*********************************************************************
 * Function print_bad_page() :
 *
 *	This function dumps data recorded in a 64 bit word in NVRAM.
 * Since the data can be recorded either from ECC trap, where the
 * code actually reads an MQH address register, or from a data compare
 * failure, in some cases you can print out the result of the decoding
 * of the ECC syndrome, and in some cases you can't.
 *-----*/
int
print_bad_page(unsigned mask, int group, unsigned int data)
{
    char *err_string;
    char *string;
    int syndrome;
    unsigned int page_addr;
    int tmp_group;
    int simm;
    int dynabus;

    if ( isdragon(mask) )
    {
	if (group > 1)
	{
	    tmp_group = group - 2;
	    dynabus = 1;	
	}
	else
	{
	    dynabus = 0;
	    tmp_group = group;
	}
    }
    else
    {
	dynabus = 0;
	tmp_group = group;
    }
   
    syndrome = data >> 24;

    simm = syndrome_table[syndrome];

    if ( isdragon(mask) )
    {
	switch (group)
	{
	    case 0 :
		string = dr_00_syndrome[simm];
		break;
	    case 1 :
		string = dr_01_syndrome[simm];
		break;
	    case 2 :
		string = dr_10_syndrome[simm];
		break;
	    case 3 :
		string = dr_11_syndrome[simm];
	}
    }	/* end of if SunDragon system */
    else	/* it is a Scorpion system */
    {
	switch (group)
	{
	    case 0 :
		string = sc_0_syndrome[simm];
		break;
	    case 1 :
		string = sc_1_syndrome[simm];
		break;
	    case 2 :
		string = sc_2_syndrome[simm];
		break;
	    case 3 :
		string = sc_3_syndrome[simm];
	}
    }	/* end of if Scorpion system */

    page_addr = data & 0x00FFFFFF;

    err_string = "\tECC Error: Dynabus %d Group %d ";

    sprintf(msgbufr,err_string, dynabus, tmp_group);
    write_log(msgbufr);
    sprintf(msgbufr,"SIMM %s Address %X\n", string, page_addr);
    write_log(msgbufr);
    return(1);
}	/* end of print_bad_page() */
