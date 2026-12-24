#!/bin/ape/sh
# Create a stub /386/lib/ape/libm.a.
#
# pepy, pepsy and rosy link with -lm, and APE has no libm: its math
# functions are in libap, which pcc links anyway, and <math.h> is right
# there in /386/include/ape.  So -lm has nothing to resolve to and 8l stops
# with `cannot open /386/lib/ape/libm.a'.
#
# An empty archive is therefore the honest answer rather than a fudge: the
# library it names really is already linked.  Plan 9's ar wants at least
# one member, so this archives a single object with no external symbols.
#
# Run once, as a system prerequisite like /bin/sh and ranlib.  The
# alternative is patching three Makefiles, which would leave the same
# failure waiting in any module not yet reached.

set -e
tmp=/tmp/mklibm.$$
mkdir -p "$tmp"
cd "$tmp"
echo 'static int p9_libm_is_in_libap;' > libmstub.c
pcc -c libmstub.c
ar rc /386/lib/ape/libm.a libmstub.8
cd /
rm -rf "$tmp"
echo "created /386/lib/ape/libm.a"
