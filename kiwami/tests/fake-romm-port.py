#!/usr/bin/env python3
"""Upstream's stand-in RomM (ui/tests/fake-romm.py), as it is, on a free port the kernel picks.

    fake-romm-port.py <port file> <library dir>
    fake-romm-port.py --self-test

Upstream's takes a port number. A port found free and closed again before the stand-in starts can go to another test in
between: the stand-in then fails, and the wait for it is answered by the other test's server. With port 0 the kernel
gives a free one that is this server's own at once. It is written to <port file> once the server listens. The FAKE_ROMM_*
variables are upstream's.
"""
import http.server
import json
import os
import runpy
import subprocess
import sys
import tempfile
import time
import urllib.request

UPSTREAM = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../ui/tests/fake-romm.py")


def serve(port_file, library):
    # upstream's script subclasses http.server's class when it runs, so this one is what it subclasses
    class Server(http.server.ThreadingHTTPServer):
        def server_activate(self):
            super().server_activate()
            with open(port_file + ".new", "w") as f:
                f.write("%d\n" % self.server_address[1])
            os.replace(port_file + ".new", port_file)

    http.server.ThreadingHTTPServer = Server
    sys.argv = [UPSTREAM, "0", library]
    runpy.run_path(UPSTREAM, run_name="__main__")


def self_test(count=8):
    """Started at once, each has a port of its own and answers on it."""
    with tempfile.TemporaryDirectory() as t:
        os.mkdir(t + "/library")
        servers = [subprocess.Popen([sys.executable, os.path.abspath(__file__), "%s/%d" % (t, i), t + "/library"],
                                    stderr=subprocess.DEVNULL) for i in range(count)]
        try:
            ports, deadline = set(), time.monotonic() + 30
            for i, s in enumerate(servers):
                while not os.path.exists("%s/%d" % (t, i)):
                    if s.poll() is not None or time.monotonic() > deadline:
                        sys.exit("fake-romm-port: server %d of %d didn't start" % (i + 1, count))
                    time.sleep(0.05)
                with open("%s/%d" % (t, i)) as f:
                    port = int(f.read())
                with urllib.request.urlopen("http://127.0.0.1:%d/api/heartbeat" % port, timeout=30) as r:
                    if "SYSTEM" not in json.load(r):
                        sys.exit("fake-romm-port: port %d doesn't answer as RomM" % port)
                ports.add(port)
            if len(ports) != count:
                sys.exit("fake-romm-port: %d servers on %d ports" % (count, len(ports)))
        finally:
            for s in servers:
                s.terminate()
            for s in servers:
                s.wait()
    print("fake-romm-port: %d servers started at once, each answering on a port of its own" % count)


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    elif len(sys.argv) == 3:
        serve(sys.argv[1], sys.argv[2])
    else:
        sys.exit(__doc__)
