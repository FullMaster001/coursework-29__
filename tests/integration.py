"""Integration checks of the local classroom server in a temporary directory.
Run: python tests/integration.py path/to/rest_server
Ensure that no other process listens on port 8080.
"""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time
from urllib.request import Request, urlopen
from urllib.error import HTTPError

server = Path(sys.argv[1]).resolve()
base = "http://127.0.0.1:8080"
api = "/api/v1.1"


def request(path, body=None, token=None):
    headers = {"Content-Type": "application/json"}
    if token:
        headers["Authorization"] = "Bearer " + token
    data = None if body is None else json.dumps(body).encode()
    req = Request(base + path, data=data, headers=headers)
    try:
        with urlopen(req, timeout=10) as res:
            return res.status, json.load(res)
    except HTTPError as exc:
        return exc.code, json.load(exc)


def main():
    with tempfile.TemporaryDirectory() as work:
        (Path(work) / "data").mkdir()
        with open(Path(work) / "server.log", "w") as log:
            proc = subprocess.Popen([str(server)], cwd=work, stdout=log, stderr=subprocess.STDOUT)
            try:
                for _ in range(100):
                    if proc.poll() is not None:
                        raise RuntimeError("Server exited; is port 8080 free?")
                    try:
                        status, res = request("/health")
                        if status == 200 and res.get("status") == "ok":
                            time.sleep(.2)
                            if proc.poll() is not None:
                                raise RuntimeError("Server exited")
                            print("GET /health: 200 OK")
                            break
                    except OSError:
                        time.sleep(.1)
                else:
                    raise RuntimeError("Server unavailable")
                status, user = request(api + "/auth/login", {"username": "user1", "password": "user1"})
                assert status == 200
                token = user["token"]
                print("Login (user): 200")
                route = api + "/works/calc-individual"
                for n, k in [(12345, 1000), (1221, 10), (56, 1), (89, 1000), (196, 1000), (0, 1), (10**9, 1)]:
                    status, res = request(route, {"number": n, "iterations": k}, token)
                    rev = int(str(n)[::-1])
                    assert status == 200 and res["reversed_value"] == rev and res["difference_value"] == n - rev
                    x, expected = n, []
                    while str(x) != str(x)[::-1] and len(expected) < k:
                        r = int(str(x)[::-1])
                        y = x + r
                        expected.append((str(x), str(r), str(y), str(y) == str(y)[::-1]))
                        x = y
                    assert [(s["number"], s["reversed"], s["sum"], s["palindrome"]) for s in res["steps"]] == expected
                    assert res["iterations_used"] == len(expected) and res["last_number"] == str(x)
                    assert res["palindrome_found"] == (str(x) == str(x)[::-1])
                    print(f"number={n}, limit={k}: HTTP 200; reverse={rev}; difference={n-rev}; "
                          f"steps={len(expected)}; found={res['palindrome_found']}; final_digits={len(str(x))}")
                for value in [{"number": -1, "iterations": 1}, {"number": 0, "iterations": 0},
                              {"number": "1", "iterations": 1}, {"number": 1}]:
                    status, res = request(route, value, token)
                    assert status == 400 and res["error"] != "Request failed"
                    print(f"Invalid {value}: HTTP 400; {res['error']}")
                status, _ = request(route, {"number": 1, "iterations": 1})
                assert status == 401
                print("Calculation without authorization: 401")
                status, history = request(api + "/works/history-individual", token=token)
                assert status == 200 and len(history) == 7
                print("Calculation history: 200; 7 successful requests stored")
                status, _ = request(api + "/admin/run-tests", token=token)
                assert status == 403
                print("Regular user accessing self-tests: 403")
                status, admin = request(api + "/auth/login", {"username": "admin1", "password": "admin1"})
                assert status == 200
                status, report = request(api + "/admin/run-tests", token=admin["token"])
                assert status == 200 and report["passed"] == report["total_tests"] == 40
                assert len([t for t in report["test_cases"] if t["name"].startswith("29:") and t["status"] == "PASSED"]) == 20
                print("Admin self-tests: 40/40 (20 base + 20 individual)")
                print("Integration checks PASSED")
            finally:
                proc.terminate()
                proc.wait(timeout=10)


if __name__ == "__main__":
    main()
