/* p9sigs.c - BSD sigblock(2)/sigsetmask(2)/sigpause(2) for ISODE under APE.
 *
 * h/manifest.h builds sigioblock()/sigiomask() out of the first two, and
 * tsap/tsaprovider.c uses them around its SIGIO-driven paths whenever
 * BSDSIGS is undefined.  support/isod.c waits with sigpause.  APE has none of the BSD signal-mask calls, but it
 * does implement POSIX sigprocmask (ape/lib/ap/plan9/sigprocmask.c), which
 * is all these need.
 *
 * The alternative was to define BSDSIGS, as ISODE does for AIX.  That is
 * wrong here: BSDSIGS switches on fcntl(F_SETOWN) and FASYNC, asynchronous
 * I/O ownership that Plan 9 has no equivalent of, so it trades two missing
 * functions for a missing kernel facility.
 *
 * A BSD mask is a bit per signal, bit (s - 1), as manifest.h's own
 * sigmask() macro has it.  With 32 bits that covers every signal APE
 * defines.
 *
 * Add p9sigs.c to compat/Makefile's CFILES and p9sigs.o to its OFILES.
 */

#include <signal.h>

#define	NBSDSIG	32

static void
tosigset(int mask, sigset_t *set)
{
	int	s;

	sigemptyset(set);
	for (s = 1; s < NBSDSIG; s++)
		if (mask & (1 << (s - 1)))
			sigaddset(set, s);
}

static int
tobsdmask(sigset_t *set)
{
	int	s, mask;

	mask = 0;
	for (s = 1; s < NBSDSIG; s++)
		if (sigismember(set, s) == 1)
			mask |= 1 << (s - 1);
	return mask;
}

int
sigblock(int mask)
{
	sigset_t	new, old;

	tosigset(mask, &new);
	if (sigprocmask(SIG_BLOCK, &new, &old) < 0)
		return 0;
	return tobsdmask(&old);
}

int
sigsetmask(int mask)
{
	sigset_t	new, old;

	tosigset(mask, &new);
	if (sigprocmask(SIG_SETMASK, &new, &old) < 0)
		return 0;
	return tobsdmask(&old);
}

int
sigpause(int mask)
{
	sigset_t	set;

	tosigset(mask, &set);
	return sigsuspend(&set);	/* -1/EINTR either way, as BSD's is */
}
