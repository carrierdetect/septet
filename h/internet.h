/* internet.h - TCP/IP abstractions */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#ifndef	_INTERNET_
#define	_INTERNET_

#include <stdint.h>

#ifndef	_MANIFEST_
#include "manifest.h"
#endif

/* SOCKETS */

#include "sys/socket.h"
/*
 * <asm/socket.h> was included here unconditionally from 2016, during the
 * first Linux port. It is a Linux kernel header: NetBSD has no asm/ at all,
 * and the SO_* constants it carries are the ones <sys/socket.h> is required
 * to define anyway. Removing it changes nothing on Linux and is the
 * difference between building and not building everywhere else.
 */
#include "netinet/in.h"
#include "arpa/inet.h"

#ifndef	SOMAXCONN
#define	SOMAXCONN	5
#endif

#if	defined(WIN) || defined(WINTLI)
#include "sys/in.h"
#else

#ifdef SVR4	/* Has a different defn for NULLVP */
#ifdef NULLVP
#undef NULLVP
#endif
#endif /* SVR4 */
#include "netinet/in.h"
#ifdef SVR4	/* Put back the ISODE defn */
#ifdef NULLVP
#undef NULLVP
#endif
#define NULLVP ((char **) 0)
#endif /* SVR4 */

#endif /* defined(WIN) || defined(WINTLI) */

int	start_tcp_client (struct sockaddr_in *sock, int priv);
int	start_tcp_server (struct sockaddr_in *sock, int backlog, int opt1, int opt2);

#if defined(SOCKETS) && !defined(TLI_TCP)
int	join_tcp_client (int fd, struct sockaddr_in *sock);
int	join_tcp_server (int fd, struct sockaddr_in *sock);
#include <unistd.h>
#define	read_tcp_socket		read
#define	write_tcp_socket	write
#define	select_tcp_socket	selsocket
#endif

#ifdef	PLAN9
/*
 * The two macros just defined expand the prototypes further down into
 * declarations of read and write themselves, which APE already prototypes in
 * <unistd.h>; 8c refuses the redeclaration. Worse, tp0ts.c does not merely
 * call write_tcp_socket, it stores it in an IFP -- an `int (*)()' -- and the
 * address of a prototyped write does not convert to that. Point both at
 * wrappers of the right shape instead; they are in compat/plan9.c.
 *
 * close_tcp_socket is deliberately left alone: it is not one of these macros
 * under SOCKETS -- only EXOS with SYS5 defines it as close -- but a real
 * function in compat/internet.c, and suppressing its declaration with the
 * other two costs tsaplisten.c its nsaps[] initialiser. [septet]
 */
#undef	read_tcp_socket
#undef	write_tcp_socket
#define	read_tcp_socket		p9read_socket
#define	write_tcp_socket	p9write_socket
int	p9read_socket (int fd, char *buf, int n);
int	p9write_socket (int fd, char *buf, int n);
#endif

#ifdef TLI_TCP
int	join_tcp_client (int fd, struct sockaddr_in *sock);
int	join_tcp_server (int fd, struct sockaddr_in *sock);
ssize_t	read_tcp_socket (int fd, char *buffer, int len);
ssize_t	write_tcp_socket (int fd, char *buffer, int len);
int	close_tcp_socket (int fd);
#define	select_tcp_socket	selsocket
#endif

#ifdef	WINTLI
int	join_tcp_client (int fd, struct sockaddr_in *sock);
int	join_tcp_server (int fd, struct sockaddr_in *sock);

#define	select_tcp_socket	selsocket
#endif

#ifdef	EXOS

#ifdef	SYS5
#define	join_tcp_client(s,f) \
	(accept ((s), (struct sockaddr *) (f)) != NOTOK ? (s) : NOTOK)
#define	join_tcp_server(s,t)	connect ((s), (struct sockaddr *) (t))

#define	read_tcp_socket		read
#define	write_tcp_socket	write
#define	close_tcp_socket	close
#define	select_tcp_socket	selsocket
#endif
#endif

#ifndef	PLAN9	/* declared as p9read_socket/p9write_socket above */
ssize_t	read_tcp_socket (int fd, void *buf, size_t n);
ssize_t	write_tcp_socket (int fd, const void *buf, size_t n);
#endif
int	close_tcp_socket (int fd);

int	select_tcp_socket (int nfds, fd_set *rfds, fd_set *wfds, fd_set *efds, int secs);

/* UDP */

#ifdef	SOCKETS
#ifndef	_DGRAM_
#include "dgram.h"
#endif

int	start_udp_server (struct sockaddr_in *sock, int backlog, int opt1, int opt2);
#define	start_udp_client	start_udp_server

#define	join_udp_server(fd,sock) \
		join_dgram_aux ((fd), (struct sockaddr *) (sock), 0)
#define	join_udp_client(fd,sock) \
		join_dgram_aux ((fd), (struct sockaddr *) (sock), 1)

#define	read_udp_socket		read_dgram_socket
#define	write_udp_socket	write_dgram_socket
#define	close_udp_socket	close_dgram_socket

#define	select_udp_socket	select_dgram_socket
#define	check_udp_socket	check_dgram_socket
#endif

/* NETDB */

#if	defined(SOCKETS) || defined (WINTLI) || defined (WIN)
#if     defined(_AIX) && defined(n_name)	/* different def in nlist.h clashes with netdb.h */
#undef n_name
#endif
#include <netdb.h>
#if   defined(_AIX) && defined(SYS5)
#define n_name          _n._n_name
#endif
#endif

#if	defined(BIND) && !defined(h_addr)
#define	h_addr	h_addr_list[0]
#endif

#define	inaddr_copy(hp,sin) \
    do { \
	size_t _hl; \
	if (int2sizet ((hp) -> h_length, &_hl) == 0) \
	    memmove ((char *) &((sin) -> sin_addr), (hp) -> h_addr, _hl); \
    } while (0)

#ifdef	EXOS
struct hostent {
	char   *h_name;		/* official name */
	char  **h_aliases;		/* alias list */
	int     h_addrtype;		/* address type: AF_INET */
	int     h_length;		/* address length: sizeof (uint32_t) == 4 */
	char   *h_addr;		/* address value: (struct in_addr *) */
};

struct servent {
	char   *s_name;		/* official name */
	char  **s_aliases;		/* alias list */
	int     s_port;		/* port number */
	char   *s_proto;		/* protocol beneath service */
};

struct hostent *gethostbyaddr (const char *, int, int), *gethostbyname (const char *);
struct servent *getservbyname (const char *, const char *);
#endif

struct hostent *gethostbystring (char *s);

/* INET */

/* under BSD42, we could simply include <arpa/inet.h> instead.  However,
   the definition of inet_addr contained therein causes problems with some
   compilers. */

char   *inet_ntoa (struct in_addr in);
#ifdef LINUX
extern in_addr_t inet_addr (const char *cp), inet_network (const char *cp);
#else
#ifndef	DG
#ifndef	HPUX
in_addr_t inet_network (const char *cp);
#else
in_addr_t inet_network (const char *cp);
#endif
#else
struct in_addr inet_addr (const char *cp), inet_network (const char *cp);
#endif
#endif
#endif
