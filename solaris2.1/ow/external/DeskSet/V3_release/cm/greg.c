#ifndef lint
static char sccsid[] = "@(#)greg.c 2.2 91/02/26 Copyr 1986 W. M. McKeeman";
#endif

/************************************************************************/
/* Program:     greg                                                    */
/* Purpose:     compute and verify information for Gregorian calendar   */
/* Copyright:   W. M. McKeeman 1986.  This program may be used or 	*/
/*		modified for any purpose so long as this copyright	*/
/*		notice is incorporated in the resulting source code.	*/
/* Input:       year, month, day                                        */
/*              day of month week & year, week of month, julian day.    */
/*              input values are zero (meaning "to be computed") or     */
/*              positive integers (meaning "to be checked and used")    */
/* Output:      consistent positive values for input:                   */
/*              return 0 if all output is valid,                        */
/*              return 1 if input is inconsistent,                      */
/*              return 2 if input is incomplete,                        */
/*              return 3 if int or long int is too short.               */
/* Example:                                                             */
/*   y = 1985; m = 12; d = 10; wd = 0; wk = 0; yd = 0;   jd = 0;        */
/*   gregorian(&y, &m, &d, &wd, &wk, &yd, &jd) returns 0 and leaves:    */
/*   y = 1985; m = 12; d = 10; wd = 3; wk = 2; yd = 344; jd = 2446410;  */
/* Method:        tableless.  see man page                              */
/************************************************************************/
#include <stdio.h>

#include "greg.h"

#define defined(e) ((e) != 0)
#define makeconsistent(v1, v2) \
    {if (defined(v1) && (v1) != (v2)) return inconsistent; else (v1) = (v2);}
#define LeapsB4(y) (((y)-1)/4 - ((y)-1)/100 + ((y)-1)/400)

#define AD0001Jan00        1721425L
#define AD1582Oct15        2299161L
#define AD14699Nov15       7090078L

int
greg(year, month, day0month, day0week, week0month, day0year, julianDay)
int *year, *month, *day0month, *day0week, *week0month, *day0year;
int *julianDay;			/* 7 significant digits */
{
    int d, w, m, y, ly, leaps;
    long int td, jd;
    if defined(*julianDay) {
        jd = *julianDay;
        if (jd <= AD0001Jan00) return inconsistent;
        td = jd - AD0001Jan00 - 1;
        y = 1 + (td -= (td+1)/146097, td += (td+1)/36524, td-(td+1)/1461)/365;
        makeconsistent(*year, y);
        d = jd - ((y-1)*365 + LeapsB4(y) + AD0001Jan00);
        makeconsistent(*day0year, d);
    }

    if (!defined(*year)) return incomplete; else y = *year;
    leaps = LeapsB4(y);
    ly = y%400 == 0 || (y%100 != 0 && y%4 == 0);

    if (!defined(*day0year)) {
        if (!defined(*month)) return incomplete;
        if (!defined(*day0month)) {
            if (!defined(*day0week)||!defined(*week0month))return incomplete;
            *day0month = 7*(*week0month-1) + *day0week - 
                (y+leaps+3055L*(*month+2)/100-84-(*month>2)*(2-ly))%7;
        }
        *day0year = 3055L*(*month+2)/100 - 91 + *day0month - (*month>2)*(2-ly);
    }

    td = (*day0year + (*day0year>59+ly)*(2-ly) + 91)*100L;
    m = td/3055 - 2;
    makeconsistent(*month, m);
    d = td%3055/100 + 1;
    makeconsistent(*day0month, d);

    jd = AD0001Jan00 + (y-1)*365 + LeapsB4(y) + *day0year;
    makeconsistent(*julianDay, jd);
    w = (jd+1)%7 + 1;
    makeconsistent(*day0week, w);
    w = (13 + *day0month - *day0week)/7;
    makeconsistent(*week0month, w);

    return *month > 12 || *julianDay < AD1582Oct15 || *day0month >
        (*month == 2 ? 28+ly : 30+(*month == 1 || *month%5%3 != 1));
}

