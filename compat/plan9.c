/* plan9.c - what Plan 9 needs that is Plan 9's own, not a libc gap. */

/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */

/*
 * Unlike compat/ecvt.c and its neighbours, nothing here is a function some
 * platforms happen to lack. snprint is a Plan 9 name, not a POSIX one, and no
 * other platform wants it; the socket wrappers exist to match a type ISODE
 * declares rather than to supply anything. So these are guarded by the
 * platform, not by a MISSING_ macro, exactly as compat/ultrix25.c is guarded
 * by ULTRIX_X25 -- in CFILES unconditionally, empty off that platform.
 */

#ifdef	PLAN9

/*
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

/*
 *
 * Under SOCKETS, h/internet.h defines read_tcp_socket and write_tcp_socket
 * as plain read and write.  That works where those are K&R functions, but
 * APE gives them ANSI prototypes -- write is
 *
 *	long write(int, const void *, unsigned long)
 *
 * -- and tsap/tp0ts.c:839 does not merely call it, it stores it in an IFP,
 * ISODE's `int (*)()'.  8c rejects the mismatched function-pointer types,
 * and it is right to: calling a long-returning function through an
 * int (*)() is undefined, whatever it happens to do on a 386.
 *
 * So Plan 9 gets wrappers with exactly IFP's shape, and internet.h points
 * the two macros at these instead of at the bare system calls.  They are
 * defined K&R-style to match the tree around them; pcc -B accepts that.
 */

#include <unistd.h>

int
p9read_socket(fd, buf, n)
int	fd;
char	*buf;
int	n;
{
	return (int) read(fd, (void *) buf, (unsigned long) n);
}

int
p9write_socket(fd, buf, n)
int	fd;
char	*buf;
int	n;
{
	return (int) write(fd, (const void *) buf, (unsigned long) n);
}

#else

/* C89 forbids an empty translation unit. */
typedef int isode_unused_plan9;

#endif
