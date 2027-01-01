#
#				 NOTICE
#
#    Acquisition, use, and distribution of this module and related
#    materials are subject to the restrictions of a license agreement.
#    Consult the Preface in the User's Manual for the full terms of
#    this agreement.
#

###############################################################################
#   Instructions to Make, for compilation of ISODE processes for PLAN 9 (APE)
###############################################################################

###############################################################################
# Options
###############################################################################

#TARGET  =	-m32
OPTIONS +=  -std=gnu17 -Wno-error=implicit-function-declaration -g -I. -I$(TOPDIR)h $(PEPYPATH) $(KRBOPT)
# TODO: -Werror=old-style-definition (to prohibit K&R-style declarations)
# TODO: -Werror=strict-prototypes (to prohibit empty declarations that don't match)
#OPTIONS	+=	$(TARGET) -fno-inline -fno-omit-frame-pointer

HDIR	=	$(TOPDIR)h/
UTILDIR	=	$(TOPDIR)util/
BINDIR	=	/usr/local/bin/
SBINDIR	=	/usr/local/sbin/
ETCDIR	=	/usr/local/etc/septet/
# /sys/log is where Plan 9 services log, and where compat/p9syslog.c already
# appends, so the logs stay in one place rather than half in /sys/log and half
# under /var, which Plan 9 does not have.
LOGDIR	=	/sys/log/septet/
INCDIRM	=	/usr/local/include/isode
INCDIR	=	$(INCDIRM)/
PEPYDIRM=	$(INCDIR)pepy
PEPYDIR	=	$(PEPYDIRM)/
PEPSYDIRM=	$(INCDIR)pepsy
PEPSYDIR=	$(PEPSYDIRM)/
LIBDIR	=	/usr/local/lib/
LINTDIR	=	/usr/local/lib/lint/

LIBISODE=	$(TOPDIR)libisode.a
LIBDSAP	=	$(TOPDIR)libdsap.a

SYSTEM	=	-bsd42
MANDIR	=	/usr/local/share/man/
MANOPTS	=	-bsd42

###############################################################################
# Shared libraries
###############################################################################

#    You can build a shared version of the ISODE library on suns under
#    SunOS 4.0 or greater. For non sparc based architecture, any
#    release greater than 4.0 will do. However, due to a bug in the
#    compiler and the size of ISODE, you will not be able to build a
#    shared ISODE unless you have SunOS 4.1 or greater.

#    First, comment out the definitions of LIBISODE and LIBDSAP above

#    Second, uncomment these three lines:

#SHAREDLIB=	shared
#LIBISODE=	-L$(TOPDIR) -lisode
#LIBDSAP=	-L$(TOPDIR) -ldsap

#    If you are not installing the libraries in the standard place
#    (/usr/lib or /usr/local/lib) you should add a "-L$(LIBDIR)" to
#    the above two lines.

#    Third, add
#		-pic		Sun 3
#		-PIC		Sparc
#    to LIBCFLAGS below

#    Finally, remove
#		-ld -x -r $@
#		mv a.out $@
#    from the .c.o rule below.

#    Having compiled and installed ISODE, you may need to run
#    /usr/etc/ldconifg to get the system to pick up the new
#    shared libraries.

###############################################################################
# Programs and Libraries
###############################################################################

MAKE	=	./make DESTDIR=$(DESTDIR) $(MFLAGS) -k
#	APE's make takes its shell from a compile-time constant and ignores
#	this setting entirely (ape/cmd/make/defs.h SHELLCOM, dosys.c). It is
#	set correctly here all the same; see port/README.md for the copy into
#	/386/bin that actually makes it work.
SHELL	=	/bin/ape/sh

LEX	=	lex
YACC	=	yacc		# Plan 9 has its own; no bison
CC      =	$(UTILDIR)pcc9
LD	=	pcc
CFLAGS  =       -B -D_POSIX_SOURCE -D_BSD_EXTENSION -DNULL=0 \
		-DHAVE_SOCK_OPTS $(OPTIONS) -DPEPSY_REALS
LIBCFLAGS=      $(CFLAGS)
LINT    =	lint
LFLAGS  =	-bhuz $(OPTIONS)
LDCC	=	$(CC)
#	Empty, and deliberately not -s. pcc's -s is not Unix's strip: pcc.c
#	passes it on as -s<arg> with ARGF(), so it consumes the FOLLOWING
#	argument -- here the -o -- and the link then writes nothing while
#	exiting 0. Plan 9 has no strip in any case; 8l omits what it is not
#	asked for.
LDFLAGS =
ARFLAGS	=	

#	Plan 9 has no ln at all: its file system has no links. Copying is the
#	local equivalent, and 17 rules across rosy, support and psap2-lpp
#	spell ln literally rather than $(LN), which port/README.md covers.
LN	=	cp

LSOCKET	=	$(KRBLIB) -lbsd

###############################################################################
# Generation Rules for library modules
###############################################################################

#	8c names its output for the architecture, so pcc -c alone leaves
#	general.8 and never general.o. make's target would never appear and
#	every file would be recompiled on every pass, so name the output.
.c.o:;		$(CC) $(LIBCFLAGS) -c -o $*.o $*.c
