#pragma ident "@(#)execute.h	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *	from
 * execute.h 2.1 90/01/18
 */

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


extern int 	    	    Number(),
    	    	    	    Array(),
			    Address(),
			    LocalDisp(),
			    GlobalRef(),
			    LocalRef(),
			    Proc(),
			    Block(),
			    ExecProc(),
			    ExecBlock(),
			    ExecFile(),
			    EndBlock();

extern void 	    	    Compile();


#define	F3MAXOP		63
#define	F3MAXNOARG	64

#define	ENDBLOCKix	F3MAXNOARG+0
#define	NUMBERix	F3MAXNOARG+1
#define	ARRAYix		F3MAXNOARG+2
#define	PROCix		F3MAXNOARG+3
#define	BLOCKix		F3MAXNOARG+4
#define	EXECPROCix	F3MAXNOARG+5
#define	EXECBLOCKix	F3MAXNOARG+6
#define	GLOBALREFix	F3MAXNOARG+7
#define	LOCALREFix	F3MAXNOARG+8
#define	ADDRESSix	F3MAXNOARG+9
#define	LOCALDISPix	F3MAXNOARG+10
#define	UNDEFINEDix	F3MAXNOARG+11


#define	CONTINUE	0
#define	ENDBLOCK	1
#define	BREAK		2
#define	RETURN		3



