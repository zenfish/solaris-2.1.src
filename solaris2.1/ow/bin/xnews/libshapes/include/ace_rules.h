#ident "@(#)ace_rules.h	23.3 91/07/07 LIBSHAPES/INCLUDE SMI"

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


/*
 * Default set of ace rules used by almost all .ace programs
 */

/* $ASSUME(boolean) code
   transforms "code" to assume that "boolean" is true */
$defprefix($ASSUME,$assume);
$replace $assume($0 == $1, $2);
$with $let($0, $1, $2);
$replace $assume($0 < $1, $2);
$with $let($0<$1, 1, $0>=$1, 0, $0<=$1, 1, $0==$1, 0, $0 != $1, 1, $2);
$replace $assume($0 > $1, $2);
$with $let($0>$1, 1, $0<=$1, 0, $0>=$1, 1, $0==$1, 0, $0 != $1, 1, $2);
$replace $assume($0 && $1, $2);
$with $assume($0, $assume($1, $2));
$replace $assume($0, $1);
$with $let($0, 1, !$0, 0, $1);
$defprefix($LET, $let);

/* $pullout(boolean) code
   pulls out tests of "boolean" from "code" if it would be profitable */
$defprefix($pullout, $pulloute);
$replace $pulloute($c0, $2); $with $2;
$replace $pulloute($0, $2);
$with $tradeoff($0 ? $assume($0, $2) : $assume(!$0, $2), $2);

/* $alwayspullout(boolean) code
   pulls out tests of "boolean" from "code" */
$defprefix($alwayspullout, $alwayspulloute);
$replace $alwayspulloute($0, $2);
$with $0 ? $assume($0, $2) : $assume(!$0, $2);

/* $pulloutiff(boolean,assertion) code
   asserts that "assertion" is true iff "boolean" is. */
$defprefix($pulloutiff, $pulloutiffe);
$replace $pulloutiffe($c0, $1, $2); $with $2;
$replace $pulloutiffe($0, $1, $2);
$with $tradeoff($0 ? $assume($1, $2) : $assume(!$1, $2), $2);

$defprefix($alwayspulloutiff, $alwayspulloutiffe);
$replace $alwayspulloutiffe($c0, $1, $2); $with $2;
$replace $alwayspulloutiffe($0, $1, $2);
$with $0 ? $assume($1, $2) : $assume(!$1, $2);

/* Lots of simple algebraic identities */
$replace $0 + 0;
$with $0;
$replace 0 + $0;
$with $0;
$replace $f0 * 0;
$with 0;
$replace $0 * 1;
$with $0;
$replace 0 * $f0;
$with 0;
$replace 1 * $0;
$with $0;
$replace $f0 += 0;
$with 0;
$replace $0 / 1;
$with $0;
$replace 0 / $f0;
$with 0;
$replace $f0 / $0;
$with 1;
$replace $0 - 0;
$with $0;
$replace $f0 - $0;
$with 0;
$replace $0 + -$1;
$with $0 - $1;
$replace -$1 + $0;
$with $0 - $1;
$replace $0 << 0;
$with $0;
$replace $0 >> 0;
$with $0;
$replace 0 << $f0;
$with 0;
$replace 0 >> $0;
$with 0;
$replace $f0 & 0;
$with 0;
$replace $0 | 0;
$with $0;
$replace 0 & $f0;
$with 0;
$replace 0 | $0;
$with $0;
$replace $f0 | ~0;
$with ~0;
$replace ~0 | $f0;
$with ~0;
$replace ~ 0 & $0;
$with $0;
$replace $0 & ~0;
$with $0;
$replace ! ($0 && $1);
$with ! $0 || !$1;
$replace ! ($0 || $1);
$with ! $0 && !$1;
$replace 0 || $0; $with $0;
$replace 1 || $f0; $with 1;
$replace $0 || 0; $with $0;
$replace $f0 || 1; $with 1;
$replace 0 && $0; $with 0;
$replace 1 && $f0; $with $0;
$replace $f0 && 0; $with 0;
$replace $0 && 1; $with $0;
$replace ! ($0 == $1);
$with $0 != $1;
$replace ! ($0 != $1);
$with $0 == $1;
$replace ! ($0 >= $1);
$with $0 < $1;
$replace ! ($0 <= $1);
$with $0 > $1;
$replace ! ($0 > $1);
$with $0 <= $1;
$replace ! ($0 < $1);
$with $0 >= $1;
$replace ! !$0;
$with $0;
$replace - -$0;
$with $0;
$replace $f0 == $0;
$with 1;
$replace $f0 <= $0; $with 1;
$replace $f0 >= $0; $with 1;
$replace $f0 < $0; $with 0;
$replace $f0 > $0; $with 0;
$replace $f0 != $0;
$with 0;
$replace    stuff > 3;
$with 0;
$replace $f0 = $0;
$with $0;
$replace for ($f0; 0; $1)
    $2;
$with 0;
$replace for ($0; 0; $1)
    $2;
$with $0;
$replace (*$0).$1;
$with $0->$1;
$defprefix($trips,$TRIPS);
$replace $f0 = $0 << $1; $with $0 <<= $1;
$replace $f0 = $0 >> $1; $with $0 >>= $1;
$replace $f0 = $0 + $1; $with $0 += $1;
$replace $f0 = $0 - $1; $with $0 -= $1;
$replace $f0 = $0 * $1; $with $0 *= $1;
$replace $f0 = $0 / $1; $with $0 /= $1;
$replace $f0 = $0 & $1; $with $0 &= $1;
$replace $f0 = $0 ^ $1; $with $0 ^= $1;
$replace $f0 = $0 | $1; $with $0 |= $1;
$replace $f0 = $1 & $0; $with $0 &= $1;
$replace $f0 = $1 ^ $0; $with $0 ^= $1;
$replace $f0 = $1 | $0; $with $0 |= $1;
$replace $0 <<= 0; $with $0;
$replace $0 >>= 0; $with $0;
$replace $0 &= 0; $with $0 = 0;
$replace $0 |= ~0; $with $0 = ~0;
$replace $0 &= ~0; $with $0;
$replace $0 |= 0; $with $0;
$replace $0 += 0; $with $0;
$replace $0 -= 0; $with $0;
$replace $0 *= 0; $with $0=0;
$replace $0 += 1; $with ++$0;
$replace $0 -= 1; $with --$0;
$replace $0 -= -1; $with ++$0;
$replace $0 += -1; $with --$0;
$replace $f0 ? $1 : $1; $with $1;
$replace $f0 && $1 || $0 && $2; $with $0 && ($1 || $2);
$replace $1 && $f0 || $2 && $0; $with ($1 || $2) && $0;
$replace $0 && ($1 && $2); $with $0 && $1 && $2;

/* Rules for helping out with $procset */

$replace $PROCEXPAND($0,$1); $with $BUILDTBLPROC($0,$DOPROCEXPAND($0,$1));
$replace $DOPROCEXPAND(($0,$1),$2); $with $pullout($0) $DOPROCEXPAND($1,$2);
$replace $DOPROCEXPAND($0,$2); $with $pullout($0) $2;

/* $switchout(var, list) code
   "list" is a comma seperated list of constants, surrounded by parenthsis.
   generates
	switch(var) {
	case ELEMENTOFLIST: $assume(var==ELEMENTOFLIST); break;
	...
	}
 */
$defprefix($switchout,$switchoute);
$replace $casecl($3,($0,$1),$2); $with {$casecl($3,$0,$2);$casecl($3,$1,$2);}
$replace $casecl($3,$0,$2); $with {case $0: $let($3,$0,$2);break;}
$replace $switchoute($0,$1,($2,$3),$4); $with switch($1) $casecl($0,($2,$3),$4);
$replace $switchoute($0,$1,$2,$3); $with if ($1==$2) $let($0,$2,$3);
$replace $switchoute($0,$1,$2); $with $switchoute($0, $0, $1, $2);

/* $specialcase(var, list) code
   is just list switchout except that it includes a "default:" clause which is
   generated without an assumed value for var (useful for factoring out
   special cases) */
$defprefix($specialcase,$specialcasee);
$replace $specialcasee($0,($1,$2),$3);	/* variable, valuelist, code */
$with switch($0) { $casecl($0,($1,$2),$3); default: $3; }
$replace $specialcasee($0,$1,$3);	/* variable, valuelist, code */
$with $pulloute($0==$1, $3);


/* $replicate(n) code
   replicates code n times.  n must be a compile time constant */

$defprefix($replicate,$REPLICATE);
$replace $REPLICATE(0,$0); $with 0;
$replace $REPLICATE(1,$0); $with $0;
$replace $REPLICATE($c0,$1); $with { $1; $REPLICATE($0-1,$1);}


/* $repeat(n) {code}  executes code n+1 times; assumes n>=0 & modifiable */
$defprefix($repeat, $repeate);
#if defined(mc68020) | defined(mc68010)
$replace $repeat($0,$1);
$with
    do $1;
    while (--$0 != -1);
#else
$replace $repeat($0,$1);
$with
    do $1;
    while (--$0 >= 0);
#endif

/* $cttrue(boolean)
   is true iff the boolean can be determined to be true at compile time.
   it's false otherwise (ie. if the boolean is false, or it's value can't be
   determined at comiple time) */
$replace $cttrue(0); $with 0;
$replace $cttrue($c0); $with 1;
$replaceafter $cttrue($0); $with 0;

/* $ctfalse(boolean)
   is true iff the boolean can be determined to be false at compile time.
   it's false otherwise (ie. if the boolean is true, or it's value can't be
   determined at comiple time) */
$replace $ctfalse(0); $with 1;
$replace $ctfalse($c0); $with 0;
$replaceafter $ctfalse($0); $with 0;

/* $ctc(expr)
   is true iff if expr is a compile time constant */
$replace $ctc($c0); $with 1;
$replaceafter $ctc($0); $with 0;
