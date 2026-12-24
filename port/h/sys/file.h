/* sys/file.h - Plan 9 APE has <fcntl.h> only; sys.file.h wants this under BSD42 */
#include <fcntl.h>

#ifndef	L_SET
#define	L_SET	0	/* lseek: absolute offset */
#define	L_INCR	1	/* lseek: relative to current */
#define	L_XTND	2	/* lseek: relative to end */
#endif
