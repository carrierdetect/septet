/* ps_flush.c - flush a presentation stream */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include <stdio.h>
#include "psap.h"

int ps_flush (PS ps) {
	if (ps -> ps_flushP)
		return (*ps -> ps_flushP) (ps);

	return OK;
}
