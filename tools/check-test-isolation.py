#!/usr/bin/env python3
# Copyright (C) 2026 Plasma Impresario contributors
# SPDX-License-Identifier: GPL-2.0-or-later
"""Check that the test suite keeps to its own data and to this machine.

Runs ctest with HOME pointing at an empty sentinel folder and with a small
connect() logger preloaded into every process. Afterwards it reports:

- every file written into the sentinel home outside the places tests are meant
  to use (Qt's test mode keeps settings and data in ~/.qttest), which would
  have gone to the real home folder of a developer;
- every TCP connection to an address other than the loopback interface, which
  would have reached a real server.

UDP connects are listed but do not fail the check: connecting a UDP socket
sends nothing, and Chromium uses one to find its route.

Linux only, and it needs a C compiler (cc) for the logger. Run it in the
development container:

    tools/check-test-isolation.py --build-dir build-container
    tools/check-test-isolation.py --build-dir build-container -- -R test_Imap_ -j4

Arguments after "--" go to ctest; the default runs the whole suite with -j4.
Exits 0 when isolated, 1 when something leaked, 2 when the check could not run.
"""

import argparse
import ipaddress
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

LOGGER = r'''
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dlfcn.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
int connect(int fd, const struct sockaddr *addr, socklen_t len)
{
    static int (*real)(int, const struct sockaddr *, socklen_t);
    if (!real)
        real = dlsym(RTLD_NEXT, "connect");
    char ip[INET6_ADDRSTRLEN] = "";
    int port = -1;
    if (addr && addr->sa_family == AF_INET) {
        const struct sockaddr_in *in = (const void *)addr;
        inet_ntop(AF_INET, &in->sin_addr, ip, sizeof ip);
        port = ntohs(in->sin_port);
    } else if (addr && addr->sa_family == AF_INET6) {
        const struct sockaddr_in6 *in = (const void *)addr;
        inet_ntop(AF_INET6, &in->sin6_addr, ip, sizeof ip);
        port = ntohs(in->sin6_port);
    }
    const char *path = getenv("IMPRESARIO_NETLOG");
    if (port >= 0 && path) {
        int type = 0;
        socklen_t size = sizeof type;
        getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &size);
        char comm[64] = "";
        FILE *c = fopen("/proc/self/comm", "r");
        if (c) {
            if (!fgets(comm, sizeof comm, c))
                comm[0] = 0;
            fclose(c);
        }
        FILE *f = fopen(path, "a");
        if (f) {
            fprintf(f, "%s\t%d\t%s\t%s", ip, port, type == SOCK_DGRAM ? "udp" : "tcp", comm[0] ? comm : "?\n");
            fclose(f);
        }
    }
    return real(fd, addr, len);
}
'''

# Where tests may write inside the home folder
ALLOWED = ('.qttest',)


def is_loopback(address):
    try:
        ip = ipaddress.ip_address(address)
    except ValueError:
        return False
    if isinstance(ip, ipaddress.IPv6Address) and ip.ipv4_mapped:
        ip = ip.ipv4_mapped
    return ip.is_loopback or ip.is_unspecified


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--build-dir', default='build', help='the CMake build folder with the tests')
    parser.add_argument('--allow', action='append', default=[],
                        help='another path inside the home folder which tests may write to')
    parser.add_argument('--keep', action='store_true', help='keep the sentinel home folder for inspection')
    parser.add_argument('ctest', nargs=argparse.REMAINDER, help='arguments for ctest after "--"')
    args = parser.parse_args()

    if not sys.platform.startswith('linux'):
        print('check-test-isolation: needs Linux (LD_PRELOAD and /proc)', file=sys.stderr)
        return 2
    compiler = shutil.which('cc') or shutil.which('gcc') or shutil.which('clang')
    if not compiler or not shutil.which('ctest'):
        print('check-test-isolation: needs cc and ctest', file=sys.stderr)
        return 2
    build = Path(args.build_dir).resolve()
    if not (build / 'CTestTestfile.cmake').exists():
        print(f'check-test-isolation: {build} has no tests; configure and build it first', file=sys.stderr)
        return 2
    ctest_args = args.ctest[1:] if args.ctest[:1] == ['--'] else args.ctest
    if not ctest_args:
        ctest_args = ['-j4', '--timeout', '600']

    work = Path(tempfile.mkdtemp(prefix='impresario-isolation-'))
    home = work / 'home'
    runtime = work / 'runtime'
    home.mkdir()
    runtime.mkdir(mode=0o700)
    source = work / 'netlog.c'
    library = work / 'netlog.so'
    netlog = work / 'connections.log'
    source.write_text(LOGGER)
    subprocess.run([compiler, '-shared', '-fPIC', '-O2', '-o', str(library), str(source), '-ldl'], check=True)

    env = {key: value for key, value in os.environ.items() if not key.startswith('XDG_')}
    env.update({
        'HOME': str(home),
        'XDG_RUNTIME_DIR': str(runtime),
        'QT_QPA_PLATFORM': 'offscreen',
        'IMPRESARIO_NETLOG': str(netlog),
        'LD_PRELOAD': ' '.join(filter(None, [str(library), os.environ.get('LD_PRELOAD', '')])),
    })
    print(f'Running ctest {" ".join(ctest_args)} with HOME={home}', flush=True)
    result = subprocess.run(['ctest', '--test-dir', str(build), *ctest_args], env=env,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    summary = [line for line in result.stdout.splitlines() if 'tests passed' in line]
    print(summary[-1] if summary else result.stdout[-2000:])

    allowed = tuple(ALLOWED) + tuple(args.allow)
    stray = sorted(str(path.relative_to(home)) for path in home.rglob('*')
                   if path.is_file() and not str(path.relative_to(home)).startswith(allowed))

    connections = {}
    if netlog.exists():
        for line in netlog.read_text(errors='replace').splitlines():
            parts = line.split('\t')
            if len(parts) == 4:
                connections.setdefault(tuple(parts[:3]), set()).add(parts[3])
    loopback = sum(1 for (address, _, _) in connections if is_loopback(address))
    external = {key: names for key, names in connections.items() if not is_loopback(key[0])}
    tcp = {key: names for key, names in external.items() if key[2] == 'tcp'}
    udp = {key: names for key, names in external.items() if key[2] == 'udp'}

    print(f'Connections: {loopback} distinct loopback endpoints, {len(tcp)} external TCP, {len(udp)} external UDP')
    for (address, port, _), names in sorted(udp.items()):
        print(f'  note: UDP connect to [{address}]:{port} from {", ".join(sorted(names))} (sends nothing)')
    for (address, port, _), names in sorted(tcp.items()):
        print(f'  LEAK: TCP connection to [{address}]:{port} from {", ".join(sorted(names))}')
    print(f'Files outside {", ".join(allowed)}: {len(stray)}')
    for path in stray:
        print(f'  LEAK: ~/{path}')

    if args.keep:
        print(f'Kept {work}')
    else:
        shutil.rmtree(work, ignore_errors=True)
    if result.returncode != 0:
        print('Some tests failed; their output is in ctest\'s log. Isolation is judged on what ran.')
    return 1 if tcp or stray else 0


if __name__ == '__main__':
    sys.exit(main())
