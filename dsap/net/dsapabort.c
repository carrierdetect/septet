/* dsapabort.c - DSAP: Lose the binding identified by the descriptor */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include "logger.h"
#include "quipu/dsap.h"
#include "quipu/watchdog.h"

extern LLog	* log_dsap;

/* RO-ABORT.REQUEST */

int DUAbortRequest (int sd, struct DSAPindication *di) {
	int			  result;
	struct RoNOTindication    rni_s;
	struct RoNOTindication  * rni = &(rni_s);

	LLOG (log_dsap, LLOG_NOTICE,
		  ("RO-ABORT-BIND.REQUEST called on %d", sd));
	watch_dog ("RoBindUAbort");
	result = RoBindUAbort (sd, rni);
	watch_dog_reset();
	if (result != OK)
		return (ronot2dsaplose (di, "D-ABORT-BIND.REQUEST", rni));
	return (OK);
}
