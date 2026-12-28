/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */

/*
 * plan9syslog.h - what <syslog.h> would declare, for a platform that has no
 * such header.
 *
 * APE has no syslog(3) at all, and compat/logger.c wants both the LOG_
 * constants and the three functions. The implementation is compat/syslog.c,
 * compiled only where MISSING_SYSLOG is asked for, which writes through Plan
 * 9's own /sys/log and falls back to stderr.
 *
 * This is deliberately not called syslog.h: a file of that name anywhere on
 * ISODE's include path would shadow the system header on every platform that
 * does have one, since -I directories are searched ahead of the system ones
 * for <> includes as well as "". The same reasoning put the Plan 9 file and
 * lseek-whence definitions into h/sys.file.h, which is ISODE's own shim, and
 * left <malloc.h> and <strings.h> with no shim at all -- h/general.h already
 * covers both once PLAN9 is known.
 *
 * The values are the conventional BSD ones. Nothing here reads a priority
 * back from the system, so only their ordering matters.
 */

#ifndef	_ISODE_PLAN9SYSLOG_H
#define	_ISODE_PLAN9SYSLOG_H

#define	LOG_EMERG	0		/* system is unusable */
#define	LOG_ALERT	1		/* action must be taken immediately */
#define	LOG_CRIT	2		/* critical conditions */
#define	LOG_ERR		3		/* error conditions */
#define	LOG_WARNING	4		/* warning conditions */
#define	LOG_NOTICE	5		/* normal but significant */
#define	LOG_INFO	6		/* informational */
#define	LOG_DEBUG	7		/* debug-level messages */

#define	LOG_PID		0x01		/* log the pid with each message */
#define	LOG_CONS	0x02		/* log to console on failure */
#define	LOG_NDELAY	0x08		/* open the connection immediately */
#define	LOG_NOWAIT	0x10		/* do not wait for child processes */

#define	LOG_USER	(1<<3)		/* random user-level messages */
#define	LOG_DAEMON	(3<<3)		/* system daemons */
#define	LOG_LOCAL0	(16<<3)		/* reserved for local use */

void	openlog (const char *ident, int logstat, int logfac);
void	syslog (int priority, const char *fmt, ...);
void	closelog (void);

#endif
