#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
"""Check that no file has lost the ISODE notice it was released with.

ISODE 8.0 is openly available but is not in the public domain. Permission to
use it is conditional, and one of the conditions is that the notice is
retained **in each module** -- not once in a LICENCE file at the top of the
tree, but in every file that carried it in 1992. A module that loses its
notice is a module we are no longer permitted to redistribute.

This is not hypothetical. Commit 91afb601, "clean up comments", swept the RCS
$Header$ and $Log$ blocks out of the tree -- which was worth doing, they are
noise -- and took the adjacent notice with it in 59 files under paradise/.
Those were restored. Nothing would have reported it, which is why this exists:
the failure is invisible to every compiler and every test, and it is only
discovered by whoever is annoyed enough to look.

The check is a comparison against the import commit rather than a rule about
what a notice looks like. Many files never carried one -- Doug Gwyn's dirent
library was placed in the public domain, and arrived bare -- so requiring a
notice everywhere would be wrong. Asking only that nothing has *lost* one
needs no judgement about which files ought to have it.

    python3 util/check-notices.py

Tier 1 tooling: this runs in CI, not on Plan 9 or Solaris. See plan.md.

Exit 0 if no file has lost its notice, 1 if any has, 2 if git cannot be read.
"""
import os
import subprocess
import sys

# The 1992 tarball, as imported by Francis ANDRE in 2016. Every ISODE file
# that is going to carry a notice carries it as of this commit.
IMPORT = 'e58b99dc'

# The operative sentence of the notice, which is identical in every file that
# has one. The surrounding block is not: the word NOTICE is indented with
# tabs in some files and spaces in others, and Makefiles delimit it with
# ##### rather than /* */. Matching the sentence sidesteps all of that.
NEEDLE = 'Acquisition, use, and distribution'


def git(*args):
    """Run git, returning stdout. Bytes, because the tree is not all UTF-8."""
    return subprocess.run(
        ['git', *args], capture_output=True, check=True).stdout


def main():
    try:
        git('cat-file', '-e', IMPORT)
    except subprocess.CalledProcessError:
        print(f'cannot read the import commit {IMPORT}: is this a shallow clone?',
              file=sys.stderr)
        return 2
    except FileNotFoundError:
        print('git not found', file=sys.stderr)
        return 2

    needle = NEEDLE.encode()
    original = git('ls-tree', '-r', '--name-only', IMPORT).decode().split('\n')
    root = git('rev-parse', '--show-toplevel').decode().strip()

    # The working tree, not HEAD: a notice removed and not yet committed is
    # still a notice removed, and this should say so before the commit rather
    # than after it. In CI the checkout is the working tree, so the two agree.
    had = lost = 0
    for path in original:
        if not path:
            continue
        try:
            with open(os.path.join(root, path), 'rb') as fh:
                content = fh.read()
        except (FileNotFoundError, IsADirectoryError, NotADirectoryError):
            continue  # deleted since 1992, which is not this check's business
        if needle not in git('show', f'{IMPORT}:{path}'):
            continue
        had += 1
        if needle not in content:
            lost += 1
            print(f'  {path}')

    if lost:
        print(f'\n{lost} of {had} files have lost the ISODE notice they were '
              f'released with.')
        print('Restore each one verbatim from the import commit:')
        print(f'    git show {IMPORT}:<path>')
        print('and put it back where ISODE had it -- after the file\'s leading')
        print('description comment, before the first #include. Retaining it is')
        print('a condition of the licence, not a courtesy.')
        return 1

    print(f'notices intact: {had} files carried the ISODE notice in 8.0 and '
          f'still do')
    return 0


if __name__ == '__main__':
    sys.exit(main())
