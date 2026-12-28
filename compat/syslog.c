/* syslog.c - syslog(3)/openlog(3)/closelog(3), for platforms that lack them. */

/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */

/*
 * APE has no syslog(3) and libbsd has no implementation of it, so
 * compat/logger.c fails to link with `_ll_log: undefined: closelog`.
 * Plan 9's own convention is a file per facility under /sys/log, with one
 * line per entry carrying a date; native libc's syslog(2) does exactly
 * that, but it is not reachable from APE, so this does it with POSIX calls.
 *
 * If /sys/log/<ident> cannot be opened -- it usually cannot, since the
 * directory belongs to sys -- entries go to stderr instead, which is what
 * a port wants during bring-up anyway.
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

#ifdef	MISSING_SYSLOG

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#ifdef	PLAN9
#include "plan9syslog.h"	/* so the definitions below are checked */
#endif

#define	IDENTLEN	64
#define	LOGLEN		4096	/* logger.c's own buffer is an order smaller */

static char	ident[IDENTLEN] = "isode";
static int	logfd = -1;
static int	logtried = 0;

void
openlog(const char *id, int option, int facility)
{
	if (id != 0 && *id != '\0') {
		strncpy(ident, id, IDENTLEN - 1);
		ident[IDENTLEN - 1] = '\0';
	}
	if (logfd >= 0) {
		close(logfd);
		logfd = -1;
	}
	logtried = 0;
}

void
syslog(int priority, const char *fmt, ...)
{
	va_list	ap;
	char	line[LOGLEN];
	char	path[IDENTLEN + 32];
	char	*when;
	int	n;
	time_t	now;

	if (logfd < 0 && !logtried) {
		logtried = 1;
		sprintf(path, "/sys/log/%s", ident);
		logfd = open(path, O_WRONLY | O_APPEND);
	}

	now = time((time_t *) 0);
	when = ctime(&now);		/* "Thu Dec 24 08:45:00 2026\n" */
	if (when != 0)
		when[24] = '\0';	/* drop its newline */

	va_start(ap, fmt);
	n = sprintf(line, "%s %s: ", when != 0 ? when : "", ident);
	vsprintf(line + n, fmt, ap);
	va_end(ap);
	strcat(line, "\n");

	if (logfd >= 0)
		(void) write(logfd, line, strlen(line));
	else {
		(void) fputs(line, stderr);
		(void) fflush(stderr);
	}
}

void
closelog(void)
{
	if (logfd >= 0)
		close(logfd);
	logfd = -1;
	logtried = 0;
}

#else

/* C89 forbids an empty translation unit. */
typedef int isode_unused_syslog;

#endif
