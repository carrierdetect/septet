# Building on NetBSD, locally

NetBSD is tier 1: it builds with cmake, like Linux, and
[doc/ci.md](ci.md) puts it on a hosted runner per commit. This file is about
getting a guest on the development machine first, which is worth doing before
any of it reaches CI -- a red pipeline that goes green over several pushes
tells you less than one build you can iterate against, and costs more.

## Use the image CI would use

`cross-platform-actions/action` boots images published by
`cross-platform-actions/netbsd-builder`, and its `src/version.ts` pins which
release. Take that same asset and a local result transfers to CI:

```shell
mkdir -p ~/osi/netbsd-image && cd ~/osi/netbsd-image
curl -sSLO https://github.com/cross-platform-actions/netbsd-builder/releases/download/v1.4.0/netbsd-11.0-x86-64.tar.zst
tar --zstd -xf netbsd-11.0-x86-64.tar.zst     # -> disk.img, kernel
qemu-img create -f qcow2 -b disk.img -F raw overlay.qcow2
```

The overlay keeps the download pristine, so a wrecked guest costs a
`qemu-img create` rather than a 264 MiB download. `disk.img` is a 256 GB
sparse raw image using about 1.4 GB. The separate `kernel` is **not** needed
for x86-64: the disk boots on its own, and the action only passes `-kernel`
for the platforms that cannot (sparc64, vax).

```shell
qemu-system-x86_64 \
  -machine type=q35,accel=kvm -cpu host -smp 4 -m 4096 \
  -display none -monitor none -serial file:console.log \
  -device virtio-scsi-pci -device scsi-hd,drive=drive0,bootindex=0 \
  -drive if=none,file=overlay.qcow2,id=drive0,cache=unsafe,format=raw \
  -device virtio-net-pci,netdev=user.0 \
  -netdev user,id=user.0,hostfwd=tcp:127.0.0.1:2847-:22,ipv6=off
```

Booted and answering SSH in about 45 seconds. Port 2847 is the action's own
choice, kept so the two agree.

## Getting in

The credentials are not where you would look for them. `netbsd.pkr.hcl`
defaults to `vagrant`, and `var_files/common.pkrvars.hcl` overrides all three
to **`runner`** -- so root's password is `runner`, not `vagrant`. Root cannot
log in over SSH regardless.

What works is that `provision.sh` gives the secondary user an **actually empty
password** and sets `PermitEmptyPasswords`, so `runner` logs in with no
credential at all. Press return at the prompt. It has `NOPASSWD: ALL` sudo.

Install a key once and the rest is scriptable:

```shell
ssh-keygen -t ed25519 -N '' -f ~/osi/netbsd-key
# then, answering the empty password prompt with return:
ssh -p 2847 runner@127.0.0.1 'mkdir -p ~/.ssh && cat >> ~/.ssh/authorized_keys' < ~/osi/netbsd-key.pub
```

## What the image has, and what it needs

Present: `cc` 12.5.0, `make` (BSD), `yacc`, `lex`, `flex`, `ar`, `ranlib`.
Absent: **cmake, python3, git, bison, gmake**. cmake comes from pkgsrc:

```shell
sudo pkgin -y update && sudo pkgin -y install cmake
```

`yacc` and `lex` in base are enough -- `find_program` looks for bison, byacc
then yacc, and flex before lex, so it finds what is there. No python3 means
the four checks in [AGENTS.md](../AGENTS.md) cannot run in the guest; run
them on the host, where the full git history lives anyway.

Copy the working tree in rather than cloning, so uncommitted work is testable:

```shell
git ls-files -z | tar --null -T - -cf - | ssh -p 2847 -i ~/osi/netbsd-key \
  runner@127.0.0.1 'rm -rf septet && mkdir septet && tar -xf - -C septet'
```

## One thing about the image itself

Its hostname does not resolve. `runnervmg1sw1` is in neither DNS nor
`/etc/hosts`, which is invisible for a build and for the transport probe, and
fatal the moment an association is attempted: the responder derives its own
application-entity title from the local hostname, so `imisc` gets a Connection
Confirm and then `association rejected: [Presentation disconnect]`, with the
listener's log ending at `T-CONNECT.INDICATION`. One line in `/etc/hosts`
fixes it:

```shell
echo "127.0.0.1 $(hostname) $(hostname).local" | sudo tee -a /etc/hosts
```

This is why the NetBSD CI job starts the listener and checks its log but does
not run an application test: the same image is what CI boots, and the job would
have to edit the guest's `/etc/hosts` first.

## What it found

The first build produced seven errors and stopped in `compat`, the first
directory built. Three defects, none of them visible on Linux:

- **`__sighandler_t`** -- glibc's name for the signal-handler type, used in 73
  casts across 28 files. Fixed with a `SIGHANDLER` typedef of our own.
- **`struct sigcontext`** in three handlers' parameter lists. Linux declares
  it, NetBSD replaced it with `ucontext_t`, and the result is a
  conflicting-types error rather than a warning.
- **`<asm/socket.h>`**, a Linux kernel header, included by `h/internet.h` and
  `tsap/tsaprovider.c`. NetBSD has no `asm/`.

Plus one redundancy that only NetBSD exposed: `compat/general.c` carried its
own `insque(3)` behind `|| defined(BSD44)`, conflicting with the one NetBSD's
libc provides.

After those, NetBSD builds the same 14 libraries and 13 programs as Linux,
with **60 warnings against Linux's 187** -- the difference is bison's
`-Wyacc` output, which NetBSD's real `yacc` does not produce.

The contract resolves differently, as it should. NetBSD gets `BSD44` and
**`MISSING_ECVT`**, so `compat/ecvt.c` is compiled and phase 4b's replacement
is exercised for real; Linux gets `LINUX` and `NFS` and neither of those.

## sparc64

The same approach, with a different machine and three traps.

**Use the action's QEMU, not the distribution's.** The `sun4u` machine in
upstream QEMU drops the IDE controller's interrupt when another PCI device
raises one first, and the guest hangs under disk and network load -- which is
what a build is. The action ships a fixed build, and a different OpenBIOS:

```shell
mkdir -p ~/osi/cpa-qemu && cd ~/osi/cpa-qemu
curl -sSLO https://github.com/cross-platform-actions/resources/releases/download/v2.1.0/qemu-system-sparc64-linux.tar
tar -xf qemu-system-sparc64-linux.tar      # -> bin/qemu, share/qemu/openbios-sparc64
```

The image is `netbsd-11.0-sparc64.tar.zst` from the same release as x86-64,
and contains **only** `disk.img` -- no kernel. It boots through OpenBIOS.

```shell
~/osi/cpa-qemu/bin/qemu -L ~/osi/cpa-qemu/share/qemu \
  -machine type=sun4u -cpu TI-UltraSparc-IIi -smp 1 -m 3072 \
  -display none -monitor none -serial file:console.log -boot c \
  -drive file=overlay.qcow2,if=ide,index=0,media=disk,format=qcow2,cache=unsafe,discard=ignore \
  -device sunhme,bus=pciB,netdev=user.0 \
  -netdev user,id=user.0,hostfwd=tcp:127.0.0.1:2848-:22,ipv6=off
```

Every one of those differs from x86-64 for a reason: IDE because `sun4u` has
no virtio-scsi and the OpenBIOS `disk` alias points at the on-board
controller; `bus=pciB` because the root bus and busA have masked slots and the
on-board NIC's FCode traps OpenBIOS; `-boot c` because OpenBIOS will not boot
the disk with `strict=off`; one CPU because `sun4u` supports no more; and
3 GiB because OpenBIOS faults at 6 GiB and the kernel panics at 4.

**A healthy boot looks exactly like a hang.** OpenBIOS prints to serial, loads
the 7550-byte FCode boot block, says

```
Evaluating FCode...
Unimplemented service set-symbol-lookup ([2] -- [0])
```

and then nothing further appears, because the kernel does not keep its console
on that line. It takes about three minutes to reach sshd. The way to tell
booting from hung is to **watch `overlay.qcow2` grow** -- only writes extend
it, so a growing overlay is a working guest. `ls` the overlay, not the console.

Everything after that is as x86-64: `pkgin -y install cmake`, copy the tree,
build. Allow **about 35 minutes** for a `-j1` build on a modest host.
