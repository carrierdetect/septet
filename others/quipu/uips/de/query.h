/* query.h - main information structure */

/*
 *                                NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#ifndef _query_h
#define _query_h

#include "quipu/util.h"

struct query {
	char defvalue [LINESIZE];
	char entered [LINESIZE];
	char displayed [LINESIZE];
	struct namelist * lp;
	int listlen;
};

#endif /* _query_h */
