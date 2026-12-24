/* p9snprint.c - Plan 9's snprint(2), for APE.
 *
 * Plan 9's yacc emits a parser skeleton written against native libc: it
 * declares `extern int snprint(char*, int, char*, ...)' and calls it in
 * yytokname.  APE has no snprint -- that is a Plan 9 name, not a POSIX one
 * -- so every yacc-generated module (pepy, pepsy, rosy, mosy, quipu) fails
 * to link with `yytokname: undefined: snprint'.
 *
 * It is snprintf with the length as an int and, unlike C99 snprintf, a
 * return of bytes actually written rather than bytes that would have been.
 * APE has vsnprintf, so this is a thin wrapper.
 *
 * Add p9snprint.c to compat/Makefile's CFILES and p9snprint.o to OFILES.
 */

#include <stdio.h>
#include <stdarg.h>

int
snprint(char *buf, int len, char *fmt, ...)
{
	va_list	ap;
	int	n;

	if (len <= 0)
		return 0;

	va_start(ap, fmt);
	n = vsnprintf(buf, (size_t) len, fmt, ap);
	va_end(ap);

	if (n < 0)
		return 0;
	if (n >= len)		/* truncated: report what was written */
		n = len - 1;
	return n;
}
