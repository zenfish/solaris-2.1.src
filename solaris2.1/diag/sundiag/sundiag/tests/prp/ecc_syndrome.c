static char     sccsid[] = "@(#)ecc_syndrome.c 1.1 7/24/92 Copyright 1984 Sun Micro";


/**********************************************************************
 * ECC Syndrome Table:
 *
 *	This table is used to determine which string to use for printing
 * U numbers of failed or missing SIMMs. The numbers in the table are 
 * indexes into arrays of strings. There is an array for each group on
 * a SunDragon system board. A Scorpion board has it's own set of string 
 * arrays. The numbers 0-3 correspond to SIMMs 0-3. The number 4 corresponds
 * to Multiple errors.
 *-----*/

unsigned char syndrome_table[] = {
	 4,0,0,4,1,4,4,4,1,4,4,4,4,4,4,4,
	 2,4,4,2,4,3,4,4,4,2,3,4,2,4,4,2,
	 2,4,4,2,4,3,0,4,4,4,3,4,2,4,4,2,
	 4,0,0,4,0,4,4,4,0,4,4,4,4,4,4,4,
	 3,4,4,2,4,3,2,4,4,4,3,4,2,4,4,2,
	 4,1,1,4,1,4,4,4,1,4,4,4,4,4,4,4,
	 4,4,2,4,0,4,4,3,4,4,4,3,4,3,3,4,
	 4,4,4,4,4,4,1,4,4,1,4,4,4,4,4,4,
	 3,4,4,2,4,3,4,4,4,0,3,4,2,4,4,2,
	 4,0,4,4,4,4,4,3,2,4,4,3,4,3,3,4,
	 4,1,1,4,1,4,4,4,1,4,4,4,4,4,4,4,
	 4,4,4,4,4,4,1,4,4,1,4,4,4,4,4,4,
	 4,0,0,4,0,4,4,4,0,4,4,4,4,4,4,4,
	 4,4,4,4,4,4,1,4,4,1,4,4,4,4,4,4,
	 4,4,4,4,4,4,1,4,4,1,4,4,4,4,4,4,
	 4,0,0,4,0,4,4,4,0,4,4,4,4,4,4,4,
};

char dr_00_syndrome[][10] = {
	{"Unum 4300"},
	{"Unum 4200"},
	{"Unum 4100"},
	{"Unum 4000"},
	{"MULTIPLE "},
};

char dr_01_syndrome[][10] = {
        {"Unum 3900"},
        {"Unum 3800"},
        {"Unum 3700"},
        {"Unum 3600"},
        {"MULTIPLE "}, 
}; 

char dr_10_syndrome[][10] = {
        {"Unum 5100"},
        {"Unum 5000"},
        {"Unum 4900"},
        {"Unum 4800"},
        {"MULTIPLE "}, 
}; 

char dr_11_syndrome[][10] = {
        {"Unum 4700"},
        {"Unum 4600"},
        {"Unum 4500"},
        {"Unum 4400"},
        {"MULTIPLE "}, 
}; 

char sc_0_syndrome[][10] = {
	{"Unum 2800"},
	{"Unum 2900"},
	{"Unum 3000"},
	{"Unum 3100"},
	{"MULTIPLE "},
};

char sc_1_syndrome[][10] = {
        {"Unum 3200"},
        {"Unum 3300"},
        {"Unum 3400"},
        {"Unum 3500"},
        {"MULTIPLE "},
}; 

char sc_2_syndrome[][10] = {
        {"Unum 3600"},
        {"Unum 3700"},
        {"Unum 3800"},
        {"Unum 3900"},
        {"MULTIPLE "},
}; 

char sc_3_syndrome[][10] = {
        {"Unum 4000"},
        {"Unum 4100"},
        {"Unum 4200"},
        {"Unum 4300"},
        {"MULTIPLE "},
}; 

/*********************************************************************
 * This table has the strings for the bit positions. This is the 
 * original table from LabPOST.
 *-----*/

char *syndrome_strs[]= {
         "*","C0","C1","D","C2","D","D","T","C3","D","D","T","D","T","T","Q",
         "C4","D","D","32","D","57","MU","D","D","37","49","D","40","D","D","44",
         "C5","D","D","33","D","61","4","D","D","MU","53","D","45","D","D","41",
         "D","0","1","D","10","D","D","MU","15","D","D","MU","D","T","T","D",
         "C6","D","D","42","D","59","39","D","D","MU","51","D","34","D","D","46",
         "D","25","29","D","27","Q","D","MU","31","D","Q","MU","D","MU","MU","D",
         "D","MU","36","D","7","D","D","54","MU","D","D","62","D","48","56","D",
         "T","D","D","MU","D","MU","22","D","D","18","MU","D","T","D","D","MU",
         "C7","D","D","47","D","63","MU","D","D","6","55","D","35","D","D","43",
         "D","5","MU","D","MU","D","D","50","38","D","D","58","D","52","60","D",
         "D","17","21","D","19","Q","D","MU","23","D","Q","MU","D","MU","MU","D",
         "T","D","D","MU","D","MU","30","D","D","26","MU","D","T","D","D","MU",
         "D","8","13","D","2","D","D","T","3","D","D","T","D","MU","MU","D",
         "T","D","D","T","D","MU","16","D","D","20","MU","D","MU","D","D","MU",
         "T","D","D","T","D","MU","24","D","D","28","MU","D","MU","D","D","MU",
         "Q","12","9","D","14","D","D","MU","11","D","D","MU","D","MU","MU","Q"
};
