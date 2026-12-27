/* str2qb.c - string to qbuf */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */

#include <search.h>
#include <stdlib.h>
#include <strings.h>
#include "psap.h"

struct qbuf *str2qb (char *s, int len, int head) {
	struct qbuf *qb,
			   *pb;

	if ((pb = (struct qbuf *) malloc_plus_int (sizeof *pb, len)) == NULL)
		return NULL;

	if (head) {
		if ((qb = (struct qbuf *) malloc (sizeof *qb)) == NULL) {
			free ((char *) pb);
			return NULL;
		}
		qb -> qb_forw = qb -> qb_back = qb;
		qb -> qb_data = NULL, qb -> qb_len = len;
		insque (pb, qb);
	} else {
		pb -> qb_forw = pb -> qb_back = pb;
		qb = pb;
	}

	pb -> qb_data = pb -> qb_base;
	if ((pb -> qb_len = len) > 0 && s) {
		if (bcopy_int (s, pb -> qb_data, len) != 0) {
			if (head) {
				remque (pb);
				free ((char *) qb);
			}
			free ((char *) pb);
			return NULL;
		}
	}

	return qb;
}
