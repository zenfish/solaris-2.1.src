/*static  char sccsid[] = "@(#)convert3-2.h 1.5 91/07/20 Copyr 1991 Sun Microsystems, Inc.";*/
/* convert3-2.h:  conversion routines for rpc.cmsd version 3 to
   rpc.cmsd version 2 data types
*/

Table_Args_2 *tableargs3_to_tableargs2();
Appt_2 *appt3_to_appt2();
Table_Res_2 *tableres3_to_tableres2();
Registration_Status_2 regstat3_to_regstat2();
Access_Args_2 *accargs3_to_accargs2();
Access_Status_2 accstat3_to_accstat2();
void id3_to_id2();
Uid_2 *uid3_to_uid2();
Range_2 *range3_to_range2();
Access_Entry_2 *acclist3_to_acclist2();

