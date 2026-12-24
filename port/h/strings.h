/* strings.h - Plan 9 APE has no <strings.h>; general.h wants one under BSDSTRS */
#include <string.h>

#ifndef index
#define index	strchr
#define rindex	strrchr
#endif
