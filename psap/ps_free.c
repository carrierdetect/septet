/* ps_free.c - free a presentation stream */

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
#include <stdlib.h>
#include "psap.h"

void ps_free (PS ps) {
	if (ps -> ps_closeP)
		(*ps -> ps_closeP) (ps);

	free ((char *) ps);
}
