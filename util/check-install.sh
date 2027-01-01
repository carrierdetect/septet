#!/bin/sh
# check-install.sh - is an installed Septet complete, and can anything use it?
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
#	cmake --install build --prefix /some/where
#	util/check-install.sh /some/where
#
# util/check-build.py checks that the build produced what it should. This
# checks the other end: that "cmake --install" put it somewhere a stranger can
# use, and that a program written outside the tree can then be compiled,
# linked and run against it. The second half is the part an inventory cannot
# do -- every missing piece found while this was being written was a header
# that existed and could not be reached, not a header that was absent.
#
# Shell and not Python, unlike the other four checks, because this one wants
# to run on the NetBSD guest as well, and that guest has no python3. It needs
# only a C compiler and the install it is pointed at.
#
# Exit 0 if the install is complete and usable, 1 if not, 2 if it cannot be
# read at all.

prefix=${1:-/usr/local}
CC=${CC:-cc}

here=$(dirname "$0")
consumer=$here/../tests/install/consumer.c
probe=$here/../tests/install/probe.py

fail=0
note() { printf '%-52s %s\n' "$1" "$2"; }
bad() { note "$1" "MISSING"; fail=$((fail + 1)); }
# Same, for a check whose answer is wrong rather than absent: "MISSING" is
# misleading when the file is there and says the wrong thing.
wrong() { note "$1" "$2"; fail=$((fail + 1)); }

if [ ! -d "$prefix" ]; then
	echo "check-install: no such prefix: $prefix" >&2
	exit 2
fi

echo "Checking the install under $prefix"
echo

# ---------------------------------------------------------------------------
# The inventory
# ---------------------------------------------------------------------------
#
# The library list is the same one util/check-build.py carries for the build
# tree, and the two have to agree: a library that stops being built fails
# there, and one that stops being installed fails here.

libs="libcompat.a libdirent.a libtsap.a libssap.a libpsap.a libpepsy.a
      libpepy.a libpsap2.a libacsap.a librosap.a librtsap.a libronot.a
      librosy.a libpsap2-lpp.a libftam.a libvt.a libisode.a
      libx500as.a libdsapcommon.a libdsapnet.a libdsap.a libdish.a"

missing=""
for f in $libs; do
	[ -f "$prefix/lib/$f" ] || missing="$missing $f"
done
if [ -n "$missing" ]; then
	note "libraries" "MISSING:$missing"
	fail=$((fail + 1))
else
	note "libraries" "all 22 present"
fi

# One header from each place they are installed, rather than all of them: if
# the directory is there with its neighbours, a single absent file is a
# mistake in a list this script would only be repeating.
for f in \
	include/isode/config.h \
	include/isode/psap.h \
	include/isode/fpkt.h \
	include/isode/quipu/syntaxes.h \
	include/isode/pepsy/UNIV.ph \
	include/isode/pepsy/UNIV-types.h \
	include/isode/pepsy/ACS-types.h \
	include/isode/pepsy/FTAM-types.h \
	include/isode/pepsy/IF-types.h \
	include/isode/pepsy/if-cdefs.h \
	include/isode/pepy/UNIV-types.h
do
	[ -f "$prefix/$f" ] || bad "$f"
done
note "headers" "present"

# The programs, by the names they install under rather than the names they
# are built as: iso.ftam and not ftamd, which is isod's business.
for f in \
	bin/pepsy bin/pepy bin/posy bin/rosy \
	bin/ftam bin/vt bin/dish bin/imisc bin/isoc \
	sbin/tsapd sbin/isod.tsap sbin/iso.ftam sbin/iso.vt \
	sbin/iso.ftam-ftp sbin/in.ftpd-ftam sbin/ros.quipu
do
	[ -x "$prefix/$f" ] || bad "$f"
done
note "programs" "present"

# -V, on every program a person types. The string has to be the same from all
# of them: twelve hand-rolled argument parsers is exactly the place where one
# would quietly stop answering, or answer with a different format, and nobody
# would notice until someone filed an interop report with no version in it.
# The responders are left out on purpose -- tsapd execs them with magic
# arguments and nobody types them.
want="Septet $(cat "$(dirname "$0")/../VERSION" 2>/dev/null)"
agreed=0
disagreed=0
for f in \
	bin/pepsy bin/pepy bin/posy bin/rosy \
	bin/ftam bin/vt bin/dish bin/imisc bin/isoc \
	sbin/tsapd sbin/iaed sbin/ros.quipu
do
	got=$("$prefix/$f" -V 2>&1 | head -1)
	case "$got" in
	"$(basename "$f"): $want ("*)
		agreed=$((agreed + 1))
		;;
	*)
		disagreed=$((disagreed + 1))
		wrong "$f -V" "said: $got"
		;;
	esac
done
if [ "$disagreed" -gt 0 ]; then
	note "-V" "$disagreed of $((agreed + disagreed)) disagree"
else
	note "-V" "all $agreed agree: $want (ISODE ...)"
fi

# The one stamp that goes on the wire. ros.quipu writes this string into its
# own Directory entry as the version attribute (quipu/ds_init.c:113), and a
# peer's quipu_version_7() requires the first word to be exactly "quipu" and
# major * 10 + minor to be at least 68 before it will shadow to this DSA,
# chain through it, or read from it without a pseudo-DSA. So the name is a
# wire contract and the number is part of the interop surface. Both are
# checked against the module's own checked-in version.major and version.minor
# -- deliberately not against VERSION, which is Septet's release number and
# has no business on the wire. See doc/versioning.md.
wire_want="quipu $(cat "$here/../quipu/version.major" 2>/dev/null)."
wire_want="$wire_want$(cat "$here/../quipu/version.minor" 2>/dev/null)"
# tr(1) rather than strings(1) or grep -a: this has to run on the tier 2
# guests too, and tr and grep are all it needs.
wire_got=$(tr -cs '[:print:]' '\n' < "$prefix/sbin/ros.quipu" 2>/dev/null |
	grep '^quipu [0-9][0-9]*\.[0-9][0-9]* #' | head -1)
case "$wire_got" in
"$wire_want #"*)
	note "wire" "ros.quipu publishes \"$wire_want\""
	;;
"")
	wrong "sbin/ros.quipu wire stamp" "carries no \"quipu N.N #\" stamp at all"
	;;
*)
	wrong "sbin/ros.quipu wire stamp" \
		"says \"${wire_got%% #*}\", wanted \"$wire_want\""
	;;
esac

# The run-time tables. Without these the programs start and then fail at
# their first tailoring read, which is how several of them were found.
for f in isotailor isomacros isoentities isobjects isoservices isoaliases \
	 isodocuments quiputailor dsaptailor
do
	[ -f "$prefix/etc/septet/$f" ] || bad "etc/septet/$f"
done
note "run-time tables" "present"

# share/man on Linux, man on the BSDs: GNUInstallDirs follows the platform,
# and NetBSD's hier(7) has no share/man. Found by running this check there,
# which is the answer to the question of whether a check that only ever runs
# on one platform is worth carrying to the other.
if [ -d "$prefix/share/man" ]; then
	mandir=$prefix/share/man
else
	mandir=$prefix/man
fi

for f in man1/ftam.1 man3/libtsap.3 man5/isotailor.5 man8/tsapd.8; do
	[ -f "$mandir/$f" ] || bad "${mandir#"$prefix"/}/$f"
done
note "manual pages" "present in $mandir"

# The service-manager files, per platform, since that is what decides which
# set was installed. Not checked for content here: the Linux job runs
# systemd-analyze verify over them, which parses them properly and resolves
# what they point at.
case $(uname -s) in
Linux)
	for f in septet-tsapd.service septet-iaed.service \
		 septet-quipu.service septet-ftpd-ftam.socket \
		 'septet-ftpd-ftam@.service'
	do
		[ -f "$prefix/lib/systemd/system/$f" ] || bad "units/$f"
	done
	note "systemd units" "present"
	;;
*BSD|DragonFly)
	for f in septet_tsapd septet_iaed septet_quipu; do
		[ -x "$prefix/share/examples/rc.d/$f" ] || bad "rc.d/$f"
	done
	note "rc.d examples" "present"
	;;
*)
	note "service-manager files" "none for $(uname -s)"
	;;
esac

[ -f "$prefix/share/doc/septet/running.md" ] || bad "share/doc/septet/running.md"

# ---------------------------------------------------------------------------
# Building something against it
# ---------------------------------------------------------------------------
#
# Two include paths, and both are needed. The first is what makes
# <isode/psap.h> work. The second is for the quoted includes inside the
# headers themselves: isode/quipu/util.h says #include "manifest.h", which
# resolves against its own directory and then along -I, so without
# $prefix/include/isode the X.500 headers cannot be included from outside.
# ISODE solved this in 1992 by rewriting every quoted include into an
# absolute path as it copied the header, which is worse: the installed header
# then differs from the one in the tree.
#
# A packaged Septet should ship a pkg-config file carrying both, so that a
# consumer never has to know this. That belongs with packaging.

cflags="-I$prefix/include -I$prefix/include/isode"
ldflags="-L$prefix/lib -lftam -lisode -lm"

tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' 0 1 2 15

echo
if $CC $cflags -o "$tmp/consumer" "$consumer" $ldflags 2> "$tmp/cc.err"; then
	note "consumer.c compiles and links" "ok"
else
	note "consumer.c compiles and links" "FAILED"
	sed 's/^/    /' "$tmp/cc.err"
	fail=$((fail + 1))
fi

if [ -x "$tmp/consumer" ]; then
	if "$tmp/consumer" > "$tmp/run.out" 2>&1; then
		note "consumer runs" "ok"
	else
		note "consumer runs" "FAILED"
		sed 's/^/    /' "$tmp/run.out"
		fail=$((fail + 1))
	fi
fi

# ---------------------------------------------------------------------------
# And compiling ASN.1 with it
# ---------------------------------------------------------------------------
#
# The installed pepsy, over a module it has never seen, in a directory that
# holds nothing else. PEPSYPATH is set rather than relying on the path
# compiled into the binary, so that this works against a staged install --
# the compiled-in path is absolute and points at where the install will
# finally live, not at where DESTDIR put it today.

cp "$probe" "$tmp/probe.py" || exit 2

if (cd "$tmp" && PEPSYPATH=".:$prefix/include/isode/pepsy" \
	"$prefix/bin/pepsy" -A -f probe.py > pepsy.out 2>&1); then
	if grep -q "Can't find file" "$tmp/pepsy.out"; then
		note "pepsy compiles a new module" "FAILED: could not read UNIV.ph"
		sed 's/^/    /' "$tmp/pepsy.out"
		fail=$((fail + 1))
	else
		note "pepsy compiles a new module" "ok"
	fi
else
	note "pepsy compiles a new module" "FAILED"
	sed 's/^/    /' "$tmp/pepsy.out"
	fail=$((fail + 1))
fi

if [ -f "$tmp/PROBE_tables.c" ]; then
	if (cd "$tmp" && $CC $cflags -c PROBE_tables.c -o PROBE_tables.o \
		2> tables.err); then
		note "its output compiles" "ok"
	else
		note "its output compiles" "FAILED"
		sed 's/^/    /' "$tmp/tables.err"
		fail=$((fail + 1))
	fi
else
	bad "PROBE_tables.c (pepsy produced nothing)"
fi

echo
if [ "$fail" -eq 0 ]; then
	echo "install complete: headers, libraries and manual pages in place,"
	echo "and an outside program builds and runs against them"
	exit 0
fi

echo "$fail check(s) failed"
exit 1
