/* p9sock.c - read/write wrappers of ISODE's own shape, for APE.
 *
 * Under SOCKETS, h/internet.h defines read_tcp_socket and write_tcp_socket
 * as plain read and write.  That works where those are K&R functions, but
 * APE gives them ANSI prototypes -- write is
 *
 *	long write(int, const void *, unsigned long)
 *
 * -- and tsap/tp0ts.c:839 does not merely call it, it stores it in an IFP,
 * ISODE's `int (*)()'.  8c rejects the mismatched function-pointer types,
 * and it is right to: calling a long-returning function through an
 * int (*)() is undefined, whatever it happens to do on a 386.
 *
 * So Plan 9 gets wrappers with exactly IFP's shape, and internet.h points
 * the two macros at these instead of at the bare system calls.  They are
 * defined K&R-style to match the tree around them; pcc -B accepts that.
 *
 * Add p9sock.c to compat/Makefile's CFILES and p9sock.o to its OFILES.
 */

#include <unistd.h>

int
p9read_socket(fd, buf, n)
int	fd;
char	*buf;
int	n;
{
	return (int) read(fd, (void *) buf, (unsigned long) n);
}

int
p9write_socket(fd, buf, n)
int	fd;
char	*buf;
int	n;
{
	return (int) write(fd, (const void *) buf, (unsigned long) n);
}
