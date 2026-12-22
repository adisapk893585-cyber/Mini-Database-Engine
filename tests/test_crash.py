"""Kill the program at random moments and check that no confirmed insert is lost."""
import os
import random
import subprocess
import sys
import tempfile
import threading
import time


def main(program):
    random.seed(5)
    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, "crash.db")
        confirmed, next_id = 0, 0
        for round_number in range(20):
            p = subprocess.Popen([program, path], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
            if round_number == 0:
                p.stdin.write("CREATE TABLE t(id PRIMARY KEY)\n")
                p.stdin.flush()
                p.stdout.readline()
            threading.Timer(random.uniform(0.02, 0.2), p.kill).start()
            first = next_id
            try:
                while True:
                    p.stdin.write(f"INSERT INTO t VALUES({next_id})\n")
                    p.stdin.flush()
                    next_id += 1
                    if "inserted" not in p.stdout.readline():
                        break
                    confirmed += 1
            except (BrokenPipeError, OSError):
                pass
            p.wait()
            try:
                p.stdin.close()  # may hold an insert the program never received
            except BrokenPipeError:
                pass
            p.stdout.close()
            out = subprocess.run([program, path], input="SELECT * FROM t\n", capture_output=True, text=True).stdout
            stored = [int(x) for x in out.split() if x.isdigit()]
            # The last insert may or may not have been saved: it was never confirmed.
            assert stored == list(range(len(stored))), "gap or wrong order"
            assert next_id - 1 <= len(stored) <= next_id, (first, next_id, len(stored))
            next_id = len(stored)
    print(f"crash test passed: 20 kills, {confirmed} confirmed inserts, none lost")


main(sys.argv[1])
