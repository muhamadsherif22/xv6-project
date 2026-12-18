#!/usr/bin/env python3

#
# python script that tests xv6 without having to boot it and type to its shell
#
# ./test-xv6.py usertests  (runs usertests)
# ./test-xv6.py -q usertests (runs the quick tests of usertests)
# ./test-xv6.py crash  (runs the crash tests)
# ./test-xv6.py log (runs the log crash test)

import argparse, os, inspect, re, signal, subprocess, sys, time
from subprocess import run

sys.stdout.reconfigure(line_buffering=True)

parser = argparse.ArgumentParser()
parser.add_argument('testrex', help="test name or regular expression")
parser.add_argument("-q", action='store_true', help="usertests quick")
args = parser.parse_args()

class QEMU(object):

    def __init__(self, reset=False):
        if reset:
            self.build_xv6()
            self.reset_fs()
        q = ["make", "qemu"]
        self.proc = subprocess.Popen(q, stdin=subprocess.PIPE,
                                      stdout=subprocess.PIPE,
                                      stderr=subprocess.STDOUT)
        os.set_blocking(self.proc.stdout.fileno(), False)
        self.output = ""
        self.outbytes = bytearray()
        self.reported = 0
        self.monitor(r"^[$] ", timeout=30)

    def reset_fs(self):
        try:
            run(["rm", "-f", "fs.img"], check=True)
            run(["make", "fs.img"], check=True)
        except subprocess.CalledProcessError as e:
            print(f"Command failed with exit code {e.returncode}")

    def build_xv6(self):
        try:
            run(["make", "kernel/kernel"], check=True)
        except subprocess.CalledProcessError as e:
            print(f"Command failed with exit code {e.returncode}")

    def save_output(self):
      try:
        with open("test-xv6.out", "w") as f:
            f.write(self.output)
            f.close()
      except OSError as e:
        print("Provided a bad results path. Error:", e)     
        
    def cmd(self, c):
        if isinstance(c, str):
            c = c.encode('utf-8')
        self.proc.stdin.write(c)
        self.proc.stdin.flush()
        
    def crash(self):
        ps = run(['ps', '-opid', '--no-headers', '--ppid', str(self.proc.pid)], stdout=subprocess.PIPE, encoding='utf8')
        kids = [int(line) for line in ps.stdout.splitlines()]
        if len(kids) == 0:
            print("no qemu")
            sys.exit(1)
        print("kill", kids[0])
        os.kill(kids[0], signal.SIGKILL)

    def stop(self):
        self.proc.terminate()

    def read(self):
        while True:
            try:
                buf = os.read(self.proc.stdout.fileno(), 4096)
            except BlockingIOError:
                break
            if len(buf) == 0:  # qemu exited
                break
            self.outbytes.extend(buf)
        self.output = self.outbytes.decode("utf-8", "replace")

    def lines(self):
        return self.output.splitlines()

    def error(self, *regexps):
        print("FAIL: match failed", regexps)
        self.save_output()
        self.stop()
        sys.exit(1)

    def match(self, *regexps, exit=True):
        found = False
        for line in self.lines():
            if any(re.match(r, line) for r in regexps):
                print(line)
                found = True
        if not found and exit:
            self.error(*regexps)
        return found

    # Print the lines matching regexp that have arrived since the last
    # call.  A trailing partial line is left for the next call, so that
    # each line is printed once, after all of it has been read.
    def progress(self, regexp):
        end = self.output.rfind("\n") + 1
        if end <= self.reported:
            return
        for line in self.output[self.reported:end].splitlines():
            if re.match(regexp, line):
                print(line)
        self.reported = end

    def monitor(self, *regexps, progress="", timeout):
        deadline = time.time() + timeout
        while True:
            time.sleep(1)
            timeleft = deadline - time.time()
            if timeleft < 0:
                self.error(*regexps)
            self.read()
            if progress:
                self.progress(progress)
            if self.match(*regexps, exit=False):
                return

def crash_log():
    q = QEMU(True)
    q.monitor(r"^[$] ", timeout=30)
    q.cmd("logstress f0 f1\n")
    names = ["f0", "f1"]
    deadline = time.time() + 30
    while time.time() < deadline:
        time.sleep(0.1)
        q.read()
        output = q.output.replace("\r", "")
        if all(re.search(r"^logstress: wrote " + name + r"$", output, re.M)
               for name in names):
            break
    else:
        print("logstress output: " + repr(q.output[-2000:]))
        q.error("logstress writers did not become ready")
    time.sleep(0.1)
    q.crash()
    q.stop()

def recover_log():
    q = QEMU()
    time.sleep(2)
    q.read()
    ok = q.match('^recovering', exit=False)
    if ok:
        q.cmd("ls\n")
        q.monitor('f1', timeout=30)
    q.stop()
    return ok

def forphan():
    q = QEMU(True)
    q.cmd("forphan\n")
    q.monitor('wait', timeout=30)
    q.crash()
    q.stop()

def dorphan():
    q = QEMU(True)
    q.cmd("dorphan\n")
    q.monitor('wait', timeout=30)
    q.crash()
    q.stop()

def recover_orphan():
    q = QEMU()
    q.monitor('^ireclaim', timeout=30)
    q.stop()

def test_log():
    print("Test recovery of log")
    for i in range(20):
        crash_log()
        ok = recover_log()
        if ok:
            print("OK")
            return
        print("log attempt ", i+1)
    print("FAIL")
    sys.exit(1)
    
def test_forphan():
    print("Test recovery of an orphaned file")
    forphan()
    recover_orphan()
    print("OK")

def test_dorphan():
    print("Test recovery of an orphaned file")
    dorphan()
    recover_orphan()
    print("OK")

def test_crash():
    test_log()
    test_forphan()
    test_dorphan()

def wait_for_prompt(q, start, timeout=30):
    deadline = time.time() + timeout
    while time.time() < deadline:
        time.sleep(0.1)
        q.read()
        if any(re.match(r"^[$] ", line)
               for line in q.output[start:].splitlines()):
            return
    q.error("xv6 shell prompt")


def check_shell(q, command, *patterns):
    # Match only the output of this command, after the shell returns.
    q.read()
    start = len(q.output)
    q.cmd(command + "\n")
    wait_for_prompt(q, start, timeout=60)
    output = q.output[start:].replace("\r", "")
    for pattern in patterns:
        if not re.search(pattern, output, re.M):
            print(f"Command: {command}\nOutput: {output}")
            q.error(pattern)


def test_reduced():
    q = QEMU(True)
    wait_for_prompt(q, 0)

    for command in ("find", "cp", "wc", "diff", "ps", "uptime", "datetime",
                    "schedtest"):
        check_shell(q, command + " ?", r"^usage: " + command + r"\b")

    check_shell(q, "find . README", r"^\./README$")
    check_shell(q, "findcheck", r"^findcheck: PASS$")
    check_shell(q, "cpcheck", r"^cpcheck: PASS$")
    check_shell(q, "cp README copy.txt")
    check_shell(q, "diff README copy.txt", r"^Files are identical$")
    check_shell(q, "cp README README", r"^cp: source and destination are the same file$")
    check_shell(q, "diff README README", r"^Files are identical$")
    check_shell(q, "wc -lw README", r"^\d+ \d+ README$")
    check_shell(q, "wc -L README", r"^\d+ README$")
    check_shell(q, "wc -c README copy.txt", r"^\d+ total$")
    check_shell(q, "echo \u00e9\U0001f642 > utf8")
    check_shell(q, "wc -c utf8", r"^3 utf8$")
    check_shell(q, "wc -L utf8", r"^2 utf8$")
    check_shell(q, "echo hi | wc -c -", r"^3 -$")
    check_shell(q, "echo hi > -sample")
    check_shell(q, "wc -c -- -sample", r"^3 -sample$")
    check_shell(q, "wctimecheck", r"^wctimecheck: PASS$")
    check_shell(q, "diffcheck", r"^diffcheck: PASS$")
    check_shell(q, "datetimecheck", r"^datetimecheck: PASS$")
    check_shell(q, "wc -z", r"^wc: unknown option -z$")
    check_shell(q, "echo changed > copy.txt")
    check_shell(q, "diff README copy.txt", r"^1 < ", r"^1 > changed$")
    check_shell(q, "diff . README", r"^diff: both inputs must be regular files$")
    check_shell(q, "ps", r"^PID PPID STATE SIZE NAME$", r"^\d+ \d+ RUNNING \d+ ps$")
    check_shell(q, "uptime", r"^\d+ ticks since boot$")
    check_shell(q, "datetime", r"^\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2} UTC$")
    mode = os.environ.get("SCHEDULER", "FCFS")
    order = "HPL" if mode == "PRIORITY" else "PHL"
    check_shell(q, "schedtest", r"^schedtest: order " + order + r"$",
                r"^schedtest: complete$")
    q.stop()
    print(f"PASS reduced-project tests ({mode})")


def test_usertests(test=""):
    timeout = 600
    opt = ""
    if args.q:
        opt = " -q"
        timeout = 300
    elif test != "":
        opt += " " + test
    q = QEMU(True)
    q.cmd("usertests" + opt + "\n")
    q.monitor('^ALL TESTS PASSED', progress='test', timeout=timeout)
    q.stop()

def main():
    print(args)
    rex = r'%s' % args.testrex
    funcs = [(obj,name) for name,obj in inspect.getmembers(sys.modules[__name__]) 
                     if (inspect.isfunction(obj) and 
                         name.startswith('test'))]
    none = True
    for (f,n) in funcs:
        if re.search(rex, n):
            none = False
            f()
    if none:
        test_usertests(test=args.testrex)

main()
