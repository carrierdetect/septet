/* syslog.h - Plan 9 APE has no syslog(3).  Declarations only: the calls still
 * need an implementation over Plan 9s own /sys/log before anything links.
 */
#ifndef	_ISODE_SYSLOG_H
#define	_ISODE_SYSLOG_H

#define	LOG_EMERG	0
#define	LOG_ALERT	1
#define	LOG_CRIT	2
#define	LOG_ERR		3
#define	LOG_WARNING	4
#define	LOG_NOTICE	5
#define	LOG_INFO	6
#define	LOG_DEBUG	7

#define	LOG_PID		0x01
#define	LOG_CONS	0x02
#define	LOG_NDELAY	0x08
#define	LOG_NOWAIT	0x10

#define	LOG_USER	(1<<3)
#define	LOG_DAEMON	(3<<3)
#define	LOG_LOCAL0	(16<<3)

extern void openlog(const char *, int, int);
extern void syslog(int, const char *, ...);
extern void closelog(void);

#endif
