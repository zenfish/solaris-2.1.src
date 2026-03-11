#ifndef lint
static  char sccsid[] = "@(#)rtable2.c 1.8 91/12/19 Copyr 1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

/*
  veneer layered on top of the real data structures for abstraction.
	implements Version 2 in terms of Version 3 types	
 */

#define RPCGEN_ACTION(routine) routine


#include <stdio.h>
#include "rtable3.h"
#include "rtable2.h"
#include <sys/param.h>
#include <sys/time.h>
#include <rpc/rpc.h>
#include "rpcextras.h"
#include "util.h"
#include "convert2-3.h"
#include "convert3-2.h"
#include "rtable2_tbl.i"


/*************** V2 PROTOCOL IMPLEMENTATION PROCS *****************/
extern void *
rtable_ping_2(svcrq)
struct svc_req *svcrq;
{
	char dummy;	
	return((void *)&dummy); /* for RPC reply */
}

/*	PROC #1		*/
extern Table_Res_2 *
rtable_lookup_2 (args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
	static Table_Res_2 *res;
	Table_Args *newargs;
	Table_Res *newres;

	if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);

	newargs = tableargs2_to_tableargs3(args);
	newres = rtable_lookup_3(newargs, svcrq); 
	
	res = tableres3_to_tableres2(newres);

	if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);
	if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);

	return(res);
}

/*	PROC #2		*/
extern Table_Res_2 *
rtable_lookup_next_larger_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res;
        Table_Args *newargs;   
        Table_Res *newres; 
 
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);
 
        newargs = tableargs2_to_tableargs3(args);
        newres = rtable_lookup_next_larger_3(newargs, svcrq);
        
        res = tableres3_to_tableres2(newres);
 
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres); 
 
        return(res);

}

/*	PROC #3		*/
extern Table_Res_2 *
rtable_lookup_next_smaller_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res; 
        Table_Args *newargs;    
        Table_Res *newres; 
  
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);
  
        newargs = tableargs2_to_tableargs3(args);
        newres = rtable_lookup_next_smaller_3(newargs, svcrq); 
         
        res = tableres3_to_tableres2(newres);
  
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);  
  
        return(res);

}

/*	PROC #4		*/
extern Table_Res_2 *
rtable_lookup_range_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res;  
        Table_Args *newargs;     
        Table_Res *newres; 
   
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);
   
        newargs = tableargs2_to_tableargs3(args); 
        newres = rtable_lookup_range_3(newargs, svcrq);  
          
        res = tableres3_to_tableres2(newres); 
   
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs); 
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);   
   
        return(res);
}

/*	PROC #5		*/
extern Table_Res_2 *
rtable_abbreviated_lookup_range_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res;   
        Table_Args *newargs;      
        Table_Res *newres; 
    
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res); 
   
        newargs = tableargs2_to_tableargs3(args);  
        newres = rtable_abbreviated_lookup_range_3(newargs, svcrq);  
           
        res = tableres3_to_tableres2(newres);  
   
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);  
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);   
    
        return(res);
}

/*	PROC #6		*/
extern Table_Res_2 *
rtable_insert_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res;
        Table_Args *newargs;
        Table_Res *newres;
    
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);
  
        newargs = tableargs2_to_tableargs3(args);
        newres = rtable_insert_3(newargs, svcrq);
         
        res = tableres3_to_tableres2(newres);
  
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);
    
        return(res);
}

/*	PROC #7	*/
extern Table_Res_2 *
rtable_delete_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res; 
        Table_Args *newargs;
        Table_Res *newres; 
     
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);
   
        newargs = tableargs2_to_tableargs3(args);
        newres = rtable_delete_3(newargs, svcrq); 
          
        res = tableres3_to_tableres2(newres); 
  
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs); 
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);
     
        return(res); 
}

/*	PROC #8		*/
extern Table_Res_2 *
rtable_delete_instance_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res; 
        Table_Args *newargs;  
        Table_Res *newres;  
       
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res); 
     
        newargs = tableargs2_to_tableargs3(args);  
        newres = rtable_delete_instance_3(newargs, svcrq);  
            
        res = tableres3_to_tableres2(newres);   
   
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);   
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);
       
        return(res);
}

/*	PROC #9	*/
extern Table_Res_2 *
rtable_change_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res;
        Table_Args *newargs; 
        Table_Res *newres;  
      
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res); 
    
        newargs = tableargs2_to_tableargs3(args); 
        newres = rtable_change_3(newargs, svcrq); 
           
        res = tableres3_to_tableres2(newres);  
  
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);  
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);
      
        return(res); 
}


/*	PROC #10	*/
extern Table_Res_2 *
rtable_change_instance_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res; 
        Table_Args *newargs;   
        Table_Res *newres;  
       
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res); 
     
        newargs = tableargs2_to_tableargs3(args);  
        newres = rtable_change_instance_3(newargs, svcrq);  
            
        res = tableres3_to_tableres2(newres);   
   
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);   
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres);
       
        return(res);
}

/*	PROC #11	*/
extern Table_Res_2 *
rtable_lookup_next_reminder_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Res_2 *res; 
        Table_Args *newargs;    
        Table_Res *newres;   
        
        if (res!=NULL) xdr_free (xdr_Table_Res_2, (char*)res);  
      
        newargs = tableargs2_to_tableargs3(args);   
        newres = rtable_lookup_next_reminder_3(newargs, svcrq);   
             
        res = tableres3_to_tableres2(newres);   
    
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);    
        if (newres!=NULL) xdr_free(xdr_Table_Res, (char*)newres); 
        
        return(res); 
}

/*	PROC #12	*/
extern Table_Status_2 *
rtable_check_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Status_2 res; 
        Table_Args *newargs;     
        Table_Status *newres;    
       
        newargs = tableargs2_to_tableargs3(args);    
        newres = rtable_check_3(newargs, svcrq);    
              
        res = tablestat3_to_tablestat2(*newres);   
     
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);     
         
        return(&res); 
}

/*	PROC #13	*/
extern Table_Status_2 *
rtable_flush_table_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static Table_Status_2 res;  
        Table_Args *newargs;     
        Table_Status *newres;     
        
        newargs = tableargs2_to_tableargs3(args);     
        newres = rtable_flush_table_3(newargs, svcrq);     
               
        res = tablestat3_to_tablestat2(*newres);    
     
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);      
          
        return(&res);
}

/*	PROC #14	*/
extern int *
rtable_size_2(args, svcrq)
Table_Args_2 *args;
struct svc_req *svcrq;
{
        static int size;   
        Table_Args *newargs;      
         
        newargs = tableargs2_to_tableargs3(args);     
        size = (*(rtable_size_3(newargs, svcrq)));      
      
        if (newargs!=NULL) xdr_free(xdr_Table_Args, (char*)newargs);       
           
        return(&size);
}

/*	PROC #15	*/
Registration_Status_2 *
register_callback_2(r, svcrq)
Registration_2 *r;
struct svc_req *svcrq;
{
        static Registration_Status_2 stat;    
        Registration *newreg;       
	Registration_Status *newstat;
          
        newreg = reg2_to_reg3(r);      
        newstat = register_callback_3(newreg, svcrq);      
                 
        stat = regstat3_to_regstat2(*newstat);      
      
        if (newreg!=NULL) xdr_free(xdr_Registration, (char*)newreg);        
	return(&stat);
}

/*	PROC #16	*/
Registration_Status_2 *
deregister_callback_2(r, svcrq)
Registration_2 *r;
struct svc_req *svcrq;
{
        static Registration_Status_2 stat;     
        Registration *newreg;          
        Registration_Status *newstat; 
           
        newreg = reg2_to_reg3(r);       
        newstat = deregister_callback_3(newreg, svcrq);       
                  
        stat = regstat3_to_regstat2(*newstat);       
       
        if (newreg!=NULL) xdr_free(xdr_Registration, (char*)newreg);        
        return(&stat);
}

/*	PROC #17	*/
extern Access_Status_2 *
rtable_set_access_2(args, svcrq)
Access_Args_2 *args;
struct svc_req *svcrq;
{
	static Access_Status_2 stat;
	Access_Args *newargs;
	Access_Status *newstat;
        
        newargs = accargs2_to_accargs3(args);     
        newstat = rtable_set_access_3(newargs, svcrq);     
               
        stat = accstat3_to_accstat2(*newstat);    
     
        if (newargs!=NULL) xdr_free(xdr_Access_Args, (char*)newargs);      
	return(&stat);
}

/*	PROC #18	*/
extern Access_Args_2 *
rtable_get_access_2(args, svcrq)
Access_Args_2 *args;
struct svc_req *svcrq;
{
        static Access_Args_2 *res;
        Access_Args *newargs;
        Access_Args *newres;
        
	if (res!=NULL) xdr_free(xdr_Access_Args_2, (char*)res);

        newargs = accargs2_to_accargs3(args);
        newres = rtable_get_access_3(newargs, svcrq);
               
        res = accargs3_to_accargs2(newres);
        
	if (newres!=NULL) xdr_free(xdr_Access_Args, (char*)newres);
        if (newargs!=NULL) xdr_free(xdr_Access_Args, (char*)newargs); 

        return(res); 
}

void initrtable2(ph)
        program_handle ph;
{
        ph->program_num = TABLEPROG;
        ph->prog[TABLEVERS_2].vers = &tableprog_2_table[0];
        ph->prog[TABLEVERS_2].nproc = sizeof(tableprog_2_table)/sizeof(tableprog_2_table[0]);
}

