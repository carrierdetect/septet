/* ecvt.c - ecvt(3), for platforms whose libc lacks it. */

/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */

/*
 * pepsy/pepsy.c, pepy/posy.c and rosy/rosy.c all call
 *
 *	cp = ecvt (r, 20, &decpt, &sign);
 *
 * when dumping an ASN.1 REAL.  ecvt is a pre-standard BSD/SysV routine --
 * withdrawn from POSIX and absent from APE -- so those three fail to link
 * with `dump_real: undefined: ecvt'.
 *
 * Contract: return a NUL-terminated string of exactly ndigit digits with
 * no decimal point, put the position of the point relative to the start of
 * that string in *decpt, and a non-zero *sign if the value is negative.
 * The result is a static buffer, which is what callers of 1992 expect.
 *
 * sprintf with %e does the conversion and the rounding; this only has to
 * take the digits apart from the exponent.
 *
 * This file is compiled on every platform and is empty on all but those whose
 * config header asks for it, so the compiled file list is identical
 * everywhere. That is the habit ISODE already follows for compat/ultrix25.c
 * and compat/hpuxx25.c, which sit in CFILES unconditionally with their
 * contents behind #ifdef X25.
 *
 * The guard is MISSING_ rather than HAVE_ so that saying nothing means "do
 * not compile this". Were it HAVE_, each of the 34 config headers already in
 * the tree would have to assert the function is present or the link would
 * find two definitions of it, and none of those platforms can be tested from
 * here.
 */

#ifdef	MISSING_ECVT

#include <stdio.h>
#include <stdlib.h>

#define	MAXDIG	40		/* callers ask for 20 */

static char	ecvtbuf[MAXDIG + 1];

char *
ecvt(double value, int ndigit, int *decpt, int *sign)
{
	char	buf[MAXDIG + 32];
	char	*p, *q;
	int	exp;

	if (ndigit < 1)
		ndigit = 1;
	if (ndigit > MAXDIG)
		ndigit = MAXDIG;

	if (value < 0.0) {
		*sign = 1;
		value = -value;
	} else
		*sign = 0;

	/* d.ddddde[+-]dd : one digit before the point, ndigit - 1 after */
	sprintf(buf, "%.*e", ndigit - 1, value);

	p = buf;
	q = ecvtbuf;
	*q++ = *p++;			/* the leading digit */
	if (*p == '.')
		p++;
	while (*p != '\0' && *p != 'e' && *p != 'E')
		*q++ = *p++;
	*q = '\0';

	exp = (*p == 'e' || *p == 'E') ? atoi(p + 1) : 0;

	/*
	 * %e puts exactly one digit before the point, so the point sits one
	 * place right of the first digit, then exp places further.  Zero is
	 * the special case: every digit is a zero and the point goes after
	 * the first of them.
	 */
	*decpt = (value == 0.0) ? 1 : exp + 1;

	return ecvtbuf;
}

#else

/* C89 forbids an empty translation unit. */
typedef int isode_unused_ecvt;

#endif
