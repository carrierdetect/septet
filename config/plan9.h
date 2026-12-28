/* plan9.h - site configuration file for Plan 9 4th edition under APE */

/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com> */

#ifndef	_CONFIG_
#define	_CONFIG_

#define	BSD42			/* Berkeley UNIX */
#define	PLAN9			/*   which is actually Plan 9 APE */
#define	BSD43			/*   4.3BSD or later */
#define	WRITEV			/* libbsd has writev(2), undeclared in any header */

#define	VSPRINTF		/* has vprintf(3s) routines */

#define	TCP			/* has TCP/IP */
#define	SOCKETS			/*   provided by APE's libbsd, PF_INET and PF_UNIX */

/* No GETDENTS and no NFS: APE has POSIX <dirent.h>, not getdirentries(2). */

/*
 * Libc gaps. APE has none of these, so compat/ compiles Septet's versions.
 * sigmask covers sigblock, sigsetmask and sigpause together: they share two
 * static helpers, and three files would mean three copies of them.
 */
#define	MISSING_ECVT
#define	MISSING_INSQUE
#define	MISSING_SIGMASK
#define	MISSING_SYSLOG

/*
 * %FIXUPS%
 *
 * Everything above answers a question h/config.h.in declares. Everything
 * below supplies something APE lacks -- a missing type, a differently spelt
 * function, a constant its headers omit. Those are not platform questions,
 * they are local repairs, and util/check-macros.py stops enforcing the
 * vocabulary here.
 */

/*
 * APE has no vfork.  Plan 9's own idiom for sharing with a child is rfork,
 * which APE does not expose either, but plain fork is the right answer
 * here: tsaprovider.c uses vfork only as fork-then-exec, and vfork's
 * shared address space and suspended parent were always an optimisation
 * rather than something the code depends on.
 */
#ifndef	vfork
#define	vfork	fork
#endif

/*
 * SIGEMT is a V7/BSD signal that POSIX never required and APE does not
 * define.  ISODE uses it as a private wakeup for its isore helper, which
 * is what a spare signal is for; manifest.h:102 already maps it to
 * SIGUSR1 on AIX, so this follows the authors' own precedent.
 *
 * Note what is *not* copied from that AIX stanza: it also defines BSDSIGS.
 * Here that would switch on fcntl(F_SETOWN) and FASYNC, asynchronous I/O
 * ownership Plan 9 has no equivalent of.  compat/p9sigs.c supplies the two
 * BSD mask calls instead, over POSIX sigprocmask.
 */
#ifndef	SIGEMT
#define	SIGEMT	SIGUSR1
#endif

/*
 * toascii() is a BSD addition that APE does not implement; compat/tailor.c
 * calls it.  As a macro it compiles away to the mask it has always been,
 * so no call is emitted and nothing needs to exist in a library.
 */
#ifndef	toascii
#define	toascii(c)	((c) & 0x7f)
#endif

/*
 * HUGE is the pre-ANSI name.  APE has HUGE_VAL only, in the
 * architecture-specific /386/include/ape/math.h -- like stdarg.h, math.h
 * is not under /sys/include/ape at all.  psap/prim2real.c wants HUGE.
 */
#ifndef	HUGE
#define	HUGE	HUGE_VAL
#endif

/*
 * APE's <errno.h> has EAGAIN (3) and EINPROGRESS (62) but no EWOULDBLOCK,
 * which is the BSD spelling of the same condition.  It has no EALREADY
 * either; nothing has needed it yet, and there is no honest POSIX
 * equivalent to map it to.
 */
#ifndef	EWOULDBLOCK
#define	EWOULDBLOCK	EAGAIN
#endif

/*
 * Signal handlers return void under APE, as POSIX says.  manifest.h:237
 * defaults SFD to int unless the platform is one it knows, and guards the
 * whole block with #ifndef SFD, so setting both here pre-empts it.  SFP
 * expands to VFP, which manifest.h typedefs at 233 - after this file is
 * included at 31, which is harmless for a macro.
 */
#define	SFD	void
#define	SFP	VFP

/*
 * K&R code relies on implicit declarations that 8c will not supply.
 * compat/logger.c calls localtime() without including <time.h>, and
 * manifest.h includes this file before anything else, so pull it in here.
 */
#include <time.h>

/*
 * ISODE leans on pre-ANSI implicit declaration for read/write/close: most
 * files never include <unistd.h>, and h/internet.h's `int write_tcp_socket
 * ();' was quietly serving as a K&R declaration of write() once the
 * SOCKETS macro had rewritten the name.  Suppress that line, as the Plan 9
 * patch must because it collides with APE's prototype, and tp0ts.c:840
 * loses its only declaration of write.
 *
 * config.h reaches every source through h/general.h, so declaring the real
 * prototypes here fixes it once rather than per file.
 */
#include <unistd.h>

/*
 * APE declares fd_set as long fds_bits[3] in <sys/select.h> but defines no
 * FD_SETSIZE; _buf.c:42 only carries the comment "assume FD_SETSIZE is 96".
 * compat/select.c dimensions arrays with it, so every consumer has to
 * hard-code the ceiling.  96 is the number APE's own select() assumes.
 */
#ifndef	FD_SETSIZE
#define	FD_SETSIZE	96
#endif

/*
 * APE has no caddr_t.  manifest.h includes this file at its line 31 and
 * first uses caddr_t at 249, in struct udvec, so defining it here is early
 * enough.
 */
typedef	char *caddr_t;

/* APE's <sys/types.h> has none of the BSD short names either. */
typedef	unsigned char	u_char;
typedef	unsigned short	u_short;
typedef	unsigned int	u_int;
typedef	unsigned long	u_long;

/*
 * Shims. APE's libbsd has bcopy and getdtablesize but not these.
 * 203 files call bzero, 132 index, 73 rindex.
 *
 * <malloc.h> and <strings.h> are supplied as h/malloc.h and h/strings.h
 * rather than shimmed here: general.h asks for them by name, and -I../h
 * puts ISODE's own h/ on the angle-bracket search path.
 */
#ifndef	lint
#define	bzero(a, n)	memset((a), 0, (n))
#define	index		strchr
#define	rindex		strrchr
#endif

#endif
