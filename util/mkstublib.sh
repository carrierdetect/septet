#!/bin/ape/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
# Create an empty archive, for a library whose contents Plan 9 already has.
#
#	mkstublib.sh /386/lib/ape/libm.a
#	mkstublib.sh <isode>/libdirent.a
#
# Two libraries in this build name something that is already linked or
# already present, and an empty archive is the honest answer to both rather
# than a fudge:
#
# libm -- pepy, pepsy and rosy link -lm, and APE has no libm: the math
# functions are in libap, which pcc links anyway, and <math.h> is in
# /386/include/ape.  Without this, 8l stops with `cannot open
# /386/lib/ape/libm.a'.
#
# libdirent -- ISODE's dirent module is a *replacement* for platforms that
# lack POSIX directory reading.  APE has it: dirent.h declares opendir,
# readdir and closedir and libap implements them.  The module itself does
# not build here (it wants <sys/errno.h>, which APE does not have) and it
# should not: building it would shadow a working implementation with a
# 1992 one.  support/Makefile names $(TOPDIR)libdirent.a unconditionally,
# so the archive has to exist.
#
# Plan 9's ar wants at least one member, so this archives a single object
# with no external symbols.

set -e
case $# in
1)	;;
*)	echo "usage: $0 archive" 1>&2; exit 1 ;;
esac

out=$1
tmp=/tmp/mkstublib.$$
mkdir -p "$tmp"
cd "$tmp"
echo 'static int p9_stub_archive;' > stub.c
pcc -c stub.c
ar rc "$out" stub.8
cd /
rm -rf "$tmp"
echo "created $out"
