# Running Septet

`[seen]` Everything here has been run, except where it says otherwise.

ISODE documented one launcher: lines added by hand to `/etc/rc.local`, in
[isode-gen.8.md](isode-gen.8.md). This file is that procedure for a machine
built after 1992, and the reasoning behind the choices the unit files make.

## What starts what

```
systemd / rc.d
 |
 +- tsapd                TCP 102 via RFC 1006, plus X.25 and TP4 if built.
 |    |                  One listener for the whole stack.
 |    |
 |    |  incoming CR -> called TSAP selector -> isoservices(5) -> execvp,
 |    |  with the connection handed over
 |    |
 |    +- iso.ftam        #259 "tsap/filestore" (also #258, #256)
 |    +- iso.vt          #260 "tsap/terminal"
 |    +- iso.ftam-ftp    #523 "tsap/ftpstore"
 |    +- ros.imisc       #518 "tsap/isode miscellany"
 |    +- isod.tsap       #128 and #129, echo and sink
 |    +- tsapd-bootstrap #1 -- not a program. tsapd recognises the name
 |                       (support/tsapd.c:619), decodes one more layer and
 |                       looks again in the ssap/ and psap/ sections
 |
 +- ros.quipu            a static responder: binds its own address, so the
 |                       listener does not exec it. This is why ISODE's own
 |                       isoservices has the line for it commented out
 |                       (support/services.db:63)
 |
 +- in.ftpd-ftam         inetd's, not the listener's: an FTP server that
                         gateways to FTAM, so it is reached on a port of its
                         own. ftpd.c:164 calls getpeername(0), so it needs
                         the connection on fd 0 as inetd left it
spawned by the library
 +- isore                SIGIO emulation for 4.2BSD, spawned by libtsap when
                         a transport descriptor is marked asynchronous.
                         Never started by hand
```

The installed `isoservices` has 42 live entries. The `iso.`, `ros.` and `lpp.`
prefixes on the installed program names are the names `tsapd` execs, not
decoration, which is why the install renames the binaries to them.

`tsapd` drops privilege per service, to the owner and group of the program it
is about to exec (`setperms`, support/tsapd.c:389), so it has to start as
root — both for that and to bind TCP 102. It also refuses to run as root if
`isoservices` is not owned by root, unless given `-r`.

## Starting it

```shell
systemctl enable --now septet-tsapd        # or septet-iaed, never both
systemctl enable --now septet-quipu        # only if this host runs a DSA
systemctl enable --now septet-ftpd-ftam.socket   # only if you want the gateway
```

On the BSDs, copy the example scripts out of `share/examples/rc.d` into
`/etc/rc.d` (`/usr/local/etc/rc.d` on FreeBSD) and set `septet_tsapd=YES` in
`/etc/rc.conf`. They are installed as examples because dropping a script
straight into the boot path is not an installer's decision to make.

Nothing is enabled by the install itself. These bind privileged ports, and one
of them reads a tailor file that still names a machine at University College
London.

**`/etc/services` needs nothing.** `tsapd` asks for `tsap`, then `iso-tsap`,
then falls back to literal 102 (support/tsapd.c:562), and
`compat/internet.c:484` carries its own table with `tsap 102/tcp` for systems
with no services file at all. Debian already ships `iso-tsap 102/tcp` in
netbase and NetBSD ships it in `/etc/services`; both were checked rather than
assumed. The socket unit for the FTP gateway carries its port number itself,
so ISODE's `ftp-ftam 531/tcp` line is not needed either.

## tsapd or iaed

They are alternatives, not layers, and the choice is the main configuration
decision this software asks you to make.

|  | `tsapd` | `iaed` |
| --- | --- | --- |
| Services come from | `isoservices(5)`, a local table | the X.500 DIT |
| How | TSAP selector looked up in the table | search for `objectClass=iSODEApplicationEntity`; listen on `presentationAddress`, exec `execVector` |
| Re-reads | on restart | every ~24 hours, or on SIGHUP |
| Needs a DSA | no | yes, reachable before it can listen at all |

`iaed` is `tsapd` compiled with `-DIAE` — one source file, 17 preprocessor
conditionals. Both bind the same transport addresses, so **they cannot both
run**. ISODE's own instruction was to replace the `tsapd` lines in `rc.local`
with `iaed` ones, and the units say the same thing with `Conflicts=` in each:
starting one stops the other, rather than letting the second fail at `bind()`
with nothing more useful than "address already in use". The rc.d scripts check
for each other in `start_precmd`, which is the closest rc.subr has to the same
idea.

Worth knowing before choosing `iaed`: it needs the Directory up before it can
listen, which is circular when the DSA is this same machine. It retries rather
than exiting, so the cost is time rather than the service, but a host that is
both DSA and gateway will be briefly unreachable on every boot.

Both tables' own manual pages say, in capitals, that their use is deprecated —
`isoentities(5)` and `isoservices(5)` alike. The 1992 direction of travel was
towards the Directory, and `iaed` is where it arrived.

`iaed` takes `-D` to say where in the DIT to look, and almost certainly needs
it; without it, it searches from the `local_DIT` position in `dsaptailor`,
which is ISODE's example. Set it with a drop-in:

```shell
systemctl edit septet-iaed
# [Service]
# ExecStart=
# ExecStart=/usr/local/sbin/iaed -f -D 'ou=Your Unit@cn=services'
```

## Before the DSA will do anything

The shipped `quiputailor` is ISODE's 1992 example, and it is a sample rather
than a configuration: `mydsaname CN=toucan`, parents at UCL, Trondheim and
Queensland, `treedir /var/db/`. At least `mydsaname` and `treedir` have to be
replaced, and the database under `treedir` has to exist — the DSA chdirs to it
itself (quipu/dsa.c:246), which is why the unit sets no `WorkingDirectory`: it
would only be overridden.

`dsaptailor` is in the same state (`dsa_address toucan localHost=17003`) and is
read by every DAP client, `dish` and `iaed` included.

## Why the units are not sandboxed

`septet-tsapd.service` carries no `ProtectSystem`, `PrivateTmp` or
`NoNewPrivileges`, and that is deliberate. Those options apply to everything
`tsapd` execs, and what it execs is whatever a site has put in `isoservices`:
an FTAM responder writing a user's files, a gateway opening an outbound
connection, possibly something local. `tsapd` also sets its uid and gid per
service from the program's own owner, so "run it as a dedicated unprivileged
user" does not apply either.

A site that knows which responders it has enabled should harden it with a
drop-in. Reasonable starting points, none of them safe to assume:

```
[Service]
NoNewPrivileges=yes          # breaks a setuid responder, if a site has one
ProtectSystem=strict         # and ReadWritePaths= for what FTAM may write
ProtectHome=read-only        # unless FTAM serves user directories
PrivateTmp=yes               # safe now the logs are not under /tmp
RestrictAddressFamilies=AF_INET AF_UNIX
```

## Where it logs

`/var/log/septet/`, created by the unit at 0750 and owned by root. ISODE
logged under `/tmp`, which is world-writable and cleared on boot; that is the
right answer for a tree you are debugging and the wrong one for a machine
expected to keep anything, so `SEPTET_LOGPATH` defaults to `/var/log/septet/`
instead and the legacy configs for the hand-built platforms agree with it.

Two consequences worth knowing. The programs create their log *files* 0666 --
`ll_open()` in `compat/logger.c` opens them through its own umask dance -- so
the directory's 0750 is the only thing keeping other local users out of them;
read them as root. And a program run by a user who cannot write there loses
its logging and nothing else: `ll_open()` returns `NOTOK` and the caller
carries on. For a build run out of a scratch prefix, either point
`-DSEPTET_LOGPATH=` somewhere writable or set `logpath:` in a tailor file of
your own.

To turn a layer up for one program without touching `/etc/septet`, write a
per-user tailor file: `isodetailor()` reads `$HOME/.<program>_tailor` after the
system one, for programs and not for daemons (`ftam2/ftam.c:305` passes
`wantuser` 1, `ftam2/ftamd.c:48` passes 0).

```shell
printf 'addrlevel:\tall\naddrfile:\t-\n' > ~/.ftam_tailor
ftam                                          # now dumps the community table
```

The libraries log at `fatal exceptions` to one file per layer --
`/var/log/septet/tsap.log` and so on -- which is what the installed
`/etc/septet/isotailor` sets. ISODE shipped that file set to `all` for every
layer, pointed at the terminal, and never installed it. The commented block at
the end of it is how to get the old behaviour back when you want a trace.

## Checking it came up

```shell
systemctl status septet-tsapd
journalctl -u septet-tsapd
sudo grep listening /var/log/septet/tsapd.log  # sudo: the directory is 0750
python3 -I tests/cotp_probe.py 127.0.0.1 102  # a Connection Confirm, from
                                              # code that shares none with it
imisc 127.0.0.1 utctime                       # the whole stack, and back
```

`tests/cotp_probe.py` is written from RFC 1006 and ISO 8073 rather than from
this tree, so it checks that the stack agrees with the standard and not only
with itself. With a called TSAP ID that no service claims it gets back a
Disconnect Request saying `OSI service tsap/"probe" not found`, which is the
correct answer and a more interesting one.

`imisc` goes further, through every layer there is. It resolves
`isode miscellany` to AEI 1.17.4.0.8 in `isoentities`, builds a presentation
address out of the Internet community, connects to 102; `tsapd` reads selector
#518 from the connect request, finds `ros.imisc` in `isoservices` and execs
it; ACSE associates, ROSE invokes `utctime`, and the answer comes back as a
UTCTime:

```
270101150409Z
```

Buried, in a default install, in several hundred lines of encoder trace —
the shipped `isotailor` turns tracing on for every layer, which is a debugging
tailor file rather than an operational one.

### When the connection succeeds and the association does not

If `cotp_probe.py` gets its Connection Confirm but `imisc` reports
`association rejected: [Presentation disconnect]`, and the listener's log ends
at `T-CONNECT.INDICATION` with nothing after it, look at whether the host can
resolve its own name:

```
unable to determine community for myhost
stub DSE lookup of service "myhost" "isode miscellany" ... failed
```

The responder works out its own application-entity title from the local
hostname, through `isomacros` and the community prefixes, so a host whose name
is in neither DNS nor `/etc/hosts` gets as far as transport and no further.
Adding the name to `/etc/hosts` is enough. Found on the NetBSD guest, which
ships without its own hostname resolvable; see [netbsd.md](netbsd.md).

### Without root, and without touching the machine

The listener wants TCP 102, and `imisc` has no way to ask for another port:
the address it builds comes from the community prefix in `isomacros`, which
ends at 102. A private network namespace gives you the port without giving
anything root:

```shell
unshare -rn sh -c 'ip link set lo up; tsapd; sleep 1; imisc 127.0.0.1 utctime'
```

which is how the round trip above was first run. Everything inside is
contained: a `tsapd` bound to 102 in there is invisible outside, and nothing
on the host changes.
