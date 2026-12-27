/* imagesbr.h - include file for image subroutines */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include "psap.h"
#include "isoaddrs.h"
#include "logger.h"

extern int   debug;
extern int   errsw;

/* GENERAL */

extern int   recording;
extern LLog *pgm_log;

/* AKA */

void	init_aka (char *pgm, int stayopen, char *dit);

/* DIRECTORY */

/* IMAGE */

struct type_IMAGE_Image {
	int     width;

	int     height;

	struct qbuf *data;
};

struct type_IMAGE_Image *fetch_image (char *local, char *domain);

/* ERRORS */

void	adios (char *what, char *fmt, ...);
void	advise (char *what, char *fmt, ...);

/* MISC */

char   *strdup ();
