#ifndef lint
static	char sccsid[] = "@(#)_SVID_error.c 1.1 92/03/26 SMI";
#endif

/*
 * Copyright (C) 1990 by Sun Microsystems, Inc.
 */

#include "libm_cdefs.h"
#define	_LIBM_CONSTANTS	(_D_INF|_D_NAN|_D_FMAX|_D_FMIN|_D_PI_RZ)
#include "libm.h"
#include "libm_synonyms.h"
#include "libm_protos.h"
#include <stdio.h>			/* fflush() and stdout */
#include <errno.h>
#include <math.h>
#include <unistd.h>			/* write() */
#undef fflush

/* 
 * Report libm exception error according to System V Interface Definition
 * (SVID).
 * Error mapping:
 *	1 -- acos(|x|>1)
 *	2 -- asin(|x|>1)
 *	3 -- atan2(+-0,+-0)
 *	4 -- hypot overflow
 *	5 -- cosh overflow
 *	6 -- exp overflow
 *	7 -- exp underflow
 *	8 -- y0(0)
 *	9 -- y0(-ve)
 *	10-- y1(0)
 *	11-- y1(-ve)
 *	12-- yn(0)
 *	13-- yn(-ve)
 *	14-- lgamma(finite) overflow
 *	15-- lgamma(-integer)
 *	16-- log(0)
 *	17-- log(x<0)
 *	18-- log10(0)
 *	19-- log10(x<0)
 *	20-- pow(0.0,0.0)
 *	21-- pow(x,y) overflow
 *	22-- pow(x,y) underflow
 *	23-- pow(0,negative) 
 *	24-- neg**non-integral
 *	25-- sinh(finite) overflow
 *	26-- sqrt(negative)
 *      27-- fmod(x,0)
 *      28-- remainder(x,0)
 *	29-- acosh(x<1)
 *	30-- atanh(|x|>1)
 *	31-- atanh(|x|=1)
 *	32-- scalb overflow
 *	33-- scalb underflow
 *	34-- j0(|x|>X_TLOSS)
 *	35-- y0(x>X_TLOSS)
 *	36-- j1(|x|>X_TLOSS)
 *	37-- y1(x>X_TLOSS)
 *	38-- jn(|x|>X_TLOSS, n)
 *	39-- yn(x>X_TLOSS, n)
 *	40-- gamma(finite) overflow
 *	41-- gamma(-integer)
 *
 * Constants: the following constants are defined in libm.h.
 *	NaN		--- Not a Number
 *	Inf		--- infinity
 *	PI_RZ		--- PI chopped to double precision format
 */

extern int __swapTE(),__swapEX();
extern enum fp_direction_type __swapRD();

#ifdef __STDC__
static double setexception(int, double);
#else	/* defined(__STDC__) */
static double setexception();
#endif	/* defined(__STDC__) */

double _SVID_libm_err(x,y,type) double x,y; int type;
{
	struct exception exc;
	double t,w, ieee_retval;

	(void) fflush(stdout);
	exc.arg1 = x;
	exc.arg2 = y;
	switch(type) {
	    case 1:
		/* acos(|x|>1) */
		exc.type = DOMAIN;
		exc.name = "acos";
		ieee_retval = setexception(3,1.0);
		exc.retval = 0.0;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if((int)_lib_version == c_issue_4) {
		    (void) write(2, "acos: DOMAIN error\n", 19);
		  }
		  errno = EDOM;
		}
		break;
	    case 2:
		/* asin(|x|>1) */
		exc.type = DOMAIN;
		exc.name = "asin";
		exc.retval = 0.0;
		ieee_retval = setexception(3,1.0);
		if((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if((int)_lib_version == c_issue_4) {
		    	(void) write(2, "asin: DOMAIN error\n", 19);
		  }
		  errno = EDOM;
		}
		break;
	    case 3:
		/* atan2(+-0,+-0) */
		exc.arg1 = y;
		exc.arg2 = x;
		exc.type = DOMAIN;
		exc.name = "atan2";
		ieee_retval = (copysign(1.0,x)==1.0)? y: copysign(PI_RZ,y);
		exc.retval = 0.0;
		if((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if((int)_lib_version == c_issue_4) {
			(void) write(2, "atan2: DOMAIN error\n", 20);
		      }
		  errno = EDOM;
		}
		break;
	    case 4:
		/* hypot(finite,finite) overflow */
		exc.type = OVERFLOW;
		exc.name = "hypot";
		ieee_retval = Inf;
		if ((int)_lib_version == c_issue_4)
		  exc.retval = HUGE;
		else
		  exc.retval = HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 5:
		/* cosh(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = "cosh";
		ieee_retval = setexception(2,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = HUGE;
		else
		  exc.retval = HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 6:
		/* exp(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = "exp";
		ieee_retval = setexception(2,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = HUGE;
		else
		  exc.retval = HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 7:
		/* exp(finite) underflow */
		exc.type = UNDERFLOW;
		exc.name = "exp";
		ieee_retval = setexception(1,1.0);
		exc.retval = 0.0;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 8:
		/* y0(0) = -inf */
		exc.type = DOMAIN;	/* should be SING for IEEE */
		exc.name = "y0";
		ieee_retval = setexception(0,-1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "y0: DOMAIN error\n", 17);
		      }
		  errno = EDOM;
		}
		break;
	    case 9:
		/* y0(x<0) = NaN */
		exc.type = DOMAIN;
		exc.name = "y0";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "y0: DOMAIN error\n", 17);
		      }
		  errno = EDOM;
		}
		break;
	    case 10:
		/* y1(0) = -inf */
		exc.type = DOMAIN;	/* should be SING for IEEE */
		exc.name = "y1";
		ieee_retval = setexception(0,-1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "y1: DOMAIN error\n", 17);
		      }
		  errno = EDOM;
		}
		break;
	    case 11:
		/* y1(x<0) = NaN */
		exc.type = DOMAIN;
		exc.name = "y1";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "y1: DOMAIN error\n", 17);
		      }
		  errno = EDOM;
		}
		break;
	    case 12:
		/* yn(n,0) = -inf */
		exc.type = DOMAIN;	/* should be SING for IEEE */
		exc.name = "yn";
		ieee_retval = setexception(0,-1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "yn: DOMAIN error\n", 17);
		      }
		  errno = EDOM;
		}
		break;
	    case 13:
		/* yn(x<0) = NaN */
		exc.type = DOMAIN;
		exc.name = "yn";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "yn: DOMAIN error\n", 17);
		      }
		  errno = EDOM;
		}
		break;
	    case 14:
		/* lgamma(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = "lgamma";
                ieee_retval = setexception(2,1.0);
                if ((int)_lib_version == c_issue_4)
                  exc.retval = HUGE;
                else
                  exc.retval = HUGE_VAL;
                if ((int)_lib_version == strict_ansi)
			errno = ERANGE;
                else if (!matherr(&exc)) {
                        errno = ERANGE;
		}
		break;
	    case 15:
		/* lgamma(-integer) or lgamma(0) */
		exc.type = SING;
		exc.name = "lgamma";
		ieee_retval = setexception(0,1.0);
                if ((int)_lib_version == c_issue_4)
                  exc.retval = HUGE;
                else
                  exc.retval = HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "lgamma: SING error\n", 19);
		      }
		  errno = EDOM;
		}
		break;
	    case 16:
		/* log(0) */
		exc.type = SING;
		exc.name = "log";
		ieee_retval = setexception(0,-1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "log: SING error\n", 16);
		      }
		  errno = EDOM;
		}
		break;
	    case 17:
		/* log(x<0) */
		exc.type = DOMAIN;
		exc.name = "log";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "log: DOMAIN error\n", 18);
		      }
		  errno = EDOM;
		}
		break;
	    case 18:
		/* log10(0) */
		exc.type = SING;
		exc.name = "log10";
		ieee_retval = setexception(0,-1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "log10: SING error\n", 18);
		      }
		  errno = EDOM;
		}
		break;
	    case 19:
		/* log10(x<0) */
		exc.type = DOMAIN;
		exc.name = "log10";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = -HUGE;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "log10: DOMAIN error\n", 20);
		      }
		  errno = EDOM;
		}
		break;
	    case 20:
		/* pow(0.0,0.0) */
		/* error only if (int)_lib_version == c_issue_4 */
		exc.type = DOMAIN;
		exc.name = "pow";
		exc.retval = 0.0;
		ieee_retval = 1.0;
		if ((int)_lib_version != c_issue_4) exc.retval = 1.0;
		else if (!matherr(&exc)) {
			(void) write(2, "pow(0,0): DOMAIN error\n", 23);
			errno = EDOM;
		}
		break;
	    case 21:
		/* pow(x,y) overflow */
		exc.type = OVERFLOW;
		exc.name = "pow";
		ieee_retval = setexception(2,1.0);
		if(signbit(x)) {
		    t = rint(y);
		    if(t==y) {
			w = rint(0.5*y);
			if(t!=(w+w)) ieee_retval = -ieee_retval;/* y is odd */
		    }
		}
		if ((int)_lib_version == c_issue_4)
		  exc.retval = ( (x>0.0) ? HUGE : -HUGE);
		else
		  exc.retval = ( (x>0.0) ? HUGE_VAL : -HUGE_VAL);
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 22:
		/* pow(x,y) underflow */
		exc.type = UNDERFLOW;
		exc.name = "pow";
		ieee_retval = 0.0;
		if(signbit(x)) {
		    t = rint(y);
		    if(t==y) {
			w = rint(0.5*y);
			if(t!=(w+w)) ieee_retval = -ieee_retval;/* y is odd */
		    }
		}
		exc.retval = ieee_retval;  /* +-0.0 */
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 23:
		/* 0**neg */
		exc.type = DOMAIN;
		exc.name = "pow";
		ieee_retval = Inf;
		{ 	long *py = (long*)&y, ahy,k,j,yisint,ly,hx;
		    /* determine if y is an odd int when x < 0
		     * yisint = 0       ... y is not an integer
		     * yisint = 1       ... y is an odd int
		     * yisint = 2       ... y is an even int
		     */  
			hx = *(long*)&x;
			ahy = py[0]&0x7fffffff; ly = py[1];
		        yisint  = 0;
		        if(ahy>=0x43400000)
		            yisint = 2;             /* even integer y */
		        else if(ahy>=0x3ff00000) {
		            k = (ahy>>20)-0x3ff;    /* exponent */
		            if(k>20) {
		                j = ly>>(52-k);
		                if((j<<(52-k))== ly) yisint = 2-(j&1);
		            } else if(ly==0) {
               		        j = ahy>>(20-k);
		                if((j<<(20-k))==ahy) yisint = 2-(j&1);
		            }
		
		        }
		   	if(hx<0&&yisint==1) ieee_retval = -ieee_retval;
		}  
		if ((int)_lib_version == c_issue_4) 
		  exc.retval = 0.0;
		else
		  exc.retval = -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "pow(0,neg): DOMAIN error\n", 25);
		      }
		  errno = EDOM;
		}
		break;
	    case 24:
		/* neg**non-integral */
		exc.type = DOMAIN;
		exc.name = "pow";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4) 
		    exc.retval = 0.0;
		else 
		    exc.retval = ieee_retval;	    /* X/Open allow NaN */
		if ((int)_lib_version == strict_ansi) 
		   errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "neg**non-integral: DOMAIN error\n", 32);
		      }
		  errno = EDOM;
		}
		break;
	    case 25:
		/* sinh(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = "sinh";
		ieee_retval = copysign(Inf,x);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = ( (x>0.0) ? HUGE : -HUGE);
		else
		  exc.retval = ( (x>0.0) ? HUGE_VAL : -HUGE_VAL);
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 26:
		/* sqrt(x<0) */
		exc.type = DOMAIN;
		exc.name = "sqrt";
		ieee_retval = setexception(3,1.0);
		if ((int)_lib_version == c_issue_4)
		  exc.retval = 0.0;
		else
		  exc.retval = ieee_retval;  /* quiet NaN */
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "sqrt: DOMAIN error\n", 19);
		      }
		  errno = EDOM;
		}
		break;
            case 27:
                /* fmod(x,0) */
                exc.type = DOMAIN;
                exc.name = "fmod";
		if(fp_class(x)==fp_quiet) 
		    ieee_retval = NaN;
		else 
		    ieee_retval = setexception(3,1.0);
                if ((int)_lib_version == c_issue_4)
                    exc.retval = x;
		else
                    exc.retval = ieee_retval;
                if ((int)_lib_version == strict_ansi)
                  errno = EDOM;
                else if (!matherr(&exc)) {
                  if ((int)_lib_version == c_issue_4) {
                    (void) write(2, "fmod:  DOMAIN error\n", 20);
                  }
                  errno = EDOM;
                }
                break;
            case 28:
                /* remainder(x,0) */
                exc.type = DOMAIN;
                exc.name = "remainder";
		if(fp_class(x)==fp_quiet) 
		    ieee_retval = NaN;
		else 
		    ieee_retval = setexception(3,1.0);
                exc.retval = NaN;
                if ((int)_lib_version == strict_ansi)
                  errno = EDOM;
                else if (!matherr(&exc)) {
                  if ((int)_lib_version == c_issue_4) {
                    (void) write(2, "remainder: DOMAIN error\n", 24);
                  }
                  errno = EDOM;
                }
                break;
            case 29:
                /* acosh(x<1) */
                exc.type = DOMAIN;
                exc.name = "acosh";
		ieee_retval = setexception(3,1.0);
                exc.retval = NaN;
                if ((int)_lib_version == strict_ansi)
                  errno = EDOM;
                else if (!matherr(&exc)) {
                  if ((int)_lib_version == c_issue_4) {
                    (void) write(2, "acosh: DOMAIN error\n", 20);
                  }
                  errno = EDOM;
                }
                break;
            case 30:
                /* atanh(|x|>1) */
                exc.type = DOMAIN;
                exc.name = "atanh";
		ieee_retval = setexception(3,1.0);
                exc.retval = NaN;
                if ((int)_lib_version == strict_ansi)
                  errno = EDOM;
                else if (!matherr(&exc)) {
                  if ((int)_lib_version == c_issue_4) {
                    (void) write(2, "atanh: DOMAIN error\n", 20);
                  }
                  errno = EDOM;
                }
                break;
            case 31:
                /* atanh(|x|=1) */
                exc.type = SING;
                exc.name = "atanh";
		ieee_retval = setexception(0,x);
                exc.retval = ieee_retval;
                if ((int)_lib_version == strict_ansi)
                  errno = EDOM;
                else if (!matherr(&exc)) {
                  if ((int)_lib_version == c_issue_4) {
                    (void) write(2, "atanh: SING error\n", 18);
                  }
                  errno = EDOM;
                }
                break;
	    case 32:
		/* scalb overflow; SVID also returns +-HUGE_VAL */
		exc.type = OVERFLOW;
		exc.name = "scalb";
		ieee_retval = setexception(2,x);
		exc.retval = x > 0.0 ? HUGE_VAL : -HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 33:
		/* scalb underflow */
		exc.type = UNDERFLOW;
		exc.name = "scalb";
		ieee_retval = setexception(1,x);
		exc.retval = ieee_retval;  /* +-0.0 */
		if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
		else if (!matherr(&exc)) {
			errno = ERANGE;
		}
		break;
	    case 34:
		/* j0(|x|>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = "j0";
                exc.retval = 0.0;
		ieee_retval = y;
                if ((int)_lib_version == strict_ansi)
                        errno = ERANGE;
                else if (!matherr(&exc)) {
                        if ((int)_lib_version == c_issue_4) {
                                (void) write(2, exc.name, 2);
                                (void) write(2, ": TLOSS error\n", 14);
                        }
                        errno = ERANGE;
                }        
		break;
	    case 35:
		/* y0(x>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = "y0";
                exc.retval = 0.0;
		ieee_retval = y;
                if ((int)_lib_version == strict_ansi)
                        errno = ERANGE;
                else if (!matherr(&exc)) {
                        if ((int)_lib_version == c_issue_4) {
                                (void) write(2, exc.name, 2);
                                (void) write(2, ": TLOSS error\n", 14);
                        }
                        errno = ERANGE;
                }        
		break;
	    case 36:
		/* j1(|x|>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = "j1";
                exc.retval = 0.0;
		ieee_retval = y;
                if ((int)_lib_version == strict_ansi)
                        errno = ERANGE;
                else if (!matherr(&exc)) {
                        if ((int)_lib_version == c_issue_4) {
                                (void) write(2, exc.name, 2);
                                (void) write(2, ": TLOSS error\n", 14);
                        }
                        errno = ERANGE;
                }        
		break;
	    case 37:
		/* y1(x>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = "y1";
                exc.retval = 0.0;
		ieee_retval = y;
                if ((int)_lib_version == strict_ansi)
                        errno = ERANGE;
                else if (!matherr(&exc)) {
                        if ((int)_lib_version == c_issue_4) {
                                (void) write(2, exc.name, 2);
                                (void) write(2, ": TLOSS error\n", 14);
                        }
                        errno = ERANGE;
                }        
		break;
	    case 38:
		/* jn(|x|>X_TLOSS) */
		/* incorrect ieee value: ieee should never be here */
                exc.type = TLOSS;
                exc.name = "jn";
                exc.retval = 0.0;
		ieee_retval = 0.0; /* shall not be used */
                if ((int)_lib_version == strict_ansi)
                        errno = ERANGE;
                else if (!matherr(&exc)) {
                        if ((int)_lib_version == c_issue_4) {
                                (void) write(2, exc.name, 2);
                                (void) write(2, ": TLOSS error\n", 14);
                        }
                        errno = ERANGE;
                }        
		break;
	    case 39:
		/* yn(x>X_TLOSS) */
		/* incorrect ieee value: ieee should never be here */
                exc.type = TLOSS;
                exc.name = "yn";
                exc.retval = 0.0;
		ieee_retval = 0.0; /* shall not be used */
                if ((int)_lib_version == strict_ansi)
                        errno = ERANGE;
                else if (!matherr(&exc)) {
                        if ((int)_lib_version == c_issue_4) {
                                (void) write(2, exc.name, 2);
                                (void) write(2, ": TLOSS error\n", 14);
                        }
                        errno = ERANGE;
                }        
		break;
	    case 40:
		/* gamma(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = "gamma";
                ieee_retval = setexception(2,1.0);
                if ((int)_lib_version == c_issue_4)
                  exc.retval = HUGE;
                else
                  exc.retval = HUGE_VAL;
                if ((int)_lib_version == strict_ansi)
		  errno = ERANGE;
                else if (!matherr(&exc)) {
                  errno = ERANGE;
                }
		break;
	    case 41:
		/* gamma(-integer) or gamma(0) */
		exc.type = SING;
		exc.name = "gamma";
		ieee_retval = setexception(0,1.0);
                if ((int)_lib_version == c_issue_4)
                  exc.retval = HUGE;
                else
                  exc.retval = HUGE_VAL;
		if ((int)_lib_version == strict_ansi)
		  errno = EDOM;
		else if (!matherr(&exc)) {
		  if ((int)_lib_version == c_issue_4) {
			(void) write(2, "gamma: SING error\n", 18);
		      }
		  errno = EDOM;
		}
		break;

	}
	if (((int)_lib_version == strict_ansi) ||
		((int)_lib_version == c_issue_4) ||
		((int)_lib_version == ansi_1))
	  return exc.retval; 
	else
	  return ieee_retval;
}


#define divbyz (1<<(int)fp_division)
#define unflow (1<<(int)fp_underflow)
#define ovflow (1<<(int)fp_overflow)
#define iexact (1<<(int)fp_inexact)
#define ivalid (1<<(int)fp_invalid)

#ifdef __STDC__
static double setexception(int n, double x)
#else
static double setexception(n,x)
int n; double x;
#endif
{
    /* n = 0     --- divided by zero
	 = 1     --- underflow
	 = 2     --- overflow
	 = 3     --- invalid
     */
	int te,ex;
	enum fp_direction_type rd;
	te = __swapTE(0); if(te!=0) (void)__swapTE(te);
	rd = __swapRD(fp_nearest); if(rd!=fp_nearest) (void)__swapRD(rd);
	switch(n) {
	    case 0:			/* divided by zero */
		if((te&divbyz)==0) 
		    {ex= __swapEX(0); (void)__swapEX(ex|divbyz); 
		     return copysign(Inf,x);}
		else return copysign(infinity(),x);
	    case 1:			/* underflow */
		if((te&unflow)==0&&rd==fp_nearest) 
		    {ex= __swapEX(0); (void)__swapEX(ex|unflow|iexact); 
		     return copysign(0.0,x);}
		else return fmin*copysign(fmin,x);
	    case 2:			/* overflow  */
		if((te&ovflow)==0&&rd==fp_nearest) 
		    {ex= __swapEX(0); (void)__swapEX(ex|ovflow|iexact); 
		     return copysign(Inf,x);}
		else return fmax*copysign(fmax,x);
	    case 3:			/* invalid */
		if((te&ivalid)==0)
		    {ex= __swapEX(0); (void)__swapEX(ex|ivalid); 
		     return copysign(NaN,x);}
		else return Inf-Inf;
	}
	/* NOTREACHED */
}
