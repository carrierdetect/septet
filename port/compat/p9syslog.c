/* p9syslog.c - syslog(3) for ISODE under APE.
 *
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
 * Add p9syslog.c to compat/Makefile's CFILES and p9syslog.o to its OFILES.
 */

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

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
