/* qb_free.c - free a list of qbufs */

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

void qb_free (struct qbuf *qb) {
	QBFREE (qb);
	free ((char *) qb);
}
