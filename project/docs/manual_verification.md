# Manual verification checklist

Use this file after the automated suite. It is a sequential, copy-paste checklist of the commands and document reviews you still need to do yourself.

[start.md](start.md) is the full project runbook. This file is the hands-on pass: one step at a time, with the working directory, exact commands, expected output, and rubric number.

Development login accounts:

- `user` / `password`
- `admin` / `s3CretP4ssword`
- `superuser` / `h4rdc0d3d`

Tick the PASS/FAIL table at the end as you complete each step.

---

## 1. Prerequisites

**Working directory:** repository root

```bash
cd "$(git rev-parse --show-toplevel)"
docker version
```

Confirm:

- Docker Desktop is running
- both the client and server sections print version information
- you can run `bash`, `openssl`, and `unzip`

All later commands assume you start from the repository root unless a `cd` is shown.

---

## 2. Rubric 1 — threat model

**Working directory:** repository root

Open [../threat_model.md](../threat_model.md).

Confirm:

- At least three assets are identified. This project documents five: embedded device, central server, user credentials, device configuration, and software update package.
- Each asset has a STRIDE table covering Spoofing, Tampering, Repudiation, Information Disclosure, Denial of Service, and Elevation of Privilege.
- At least four STRIDE categories per asset include a threat and a mitigation.
- Categories without an applicable threat are marked N/A.

Expected result: the document satisfies rubric 1.

---

## 3. Rubric 2 — user role matrix

**Working directory:** repository root

Open [../user_role_matrix.md](../user_role_matrix.md).

Confirm:

- Three accounts: Device Operator, System Administrator, Data Viewer.
- At least four functions: view collected data, collect device data, change device configuration, update device software, disable devices.
- Permissions follow least privilege:
  - Data Viewer can view collected data only
  - Device Operator can view and collect data
  - Only System Administrator can change configuration, update software, or disable devices
- Each permission has a short rationale.

Expected result: the document satisfies rubric 2.

---

## 4. Rubric 3 — Step 3 login

**Working directory:** `project/starter/step3`

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step3"
docker build -t embedded-step3 .
docker run --rm -it embedded-step3
```

At the prompts, enter:

```text
user
password
exit
```

Expected result:

```text
Enter username: user
Enter password: password
Login successful!
```

After `exit`, `start.sh` starts login again. Press `Ctrl+C` to stop the container.

Optional non-interactive check:

```bash
docker run --rm embedded-step3 bash -lc '/app/generate_hashed_users && cat /app/hashed_users.txt && printf "user\npassword\nexit\n" | /app/login'
```

Expected `hashed_users.txt` format: `username:salt:hashed_password`. Salts for `user`, `admin`, and `superuser` should differ.

---

## 5. Rubric 4 — Step 4 long input

**Working directory:** `project/starter/step4`

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step4"
docker build -t embedded-step4 .
docker run --rm -it embedded-step4
```

Use a string longer than 64 characters, for example:

```text
aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
```

Run these checks in the same session, in order:

1. Long username  
   Enter the long string at `Enter username:`.  
   Expected: `Input is too long.` The program does not crash.

2. Long password  
   Enter `user`, then the long string at `Enter password:`.  
   Expected: `Input is too long.` The program does not crash.

3. Normal login  
   Enter `user`, then `password`.  
   Expected: `Login successful!`

4. Long command  
   After the successful login, enter the long string at the command prompt.  
   Expected: `Input is too long.` The program does not crash.

5. Exit  
   Enter `exit`, then press `Ctrl+C`.

Expected result: long username, long password, and long command are rejected safely, and normal login still works.

---

## 6. Rubric 5 — lockout

**Working directory:** `project/starter/step4`

Start a fresh interactive session so the credential file is generated again:

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step4"
docker run --rm -it --name step4-lockout embedded-step4
```

In that session:

1. Fail login for `user` with a wrong password. Expected: `Login failed.`
2. Fail again. Expected: `Login failed.`
3. Fail a third time. Expected:

```text
Login failed.
Account locked for 5 seconds.
```

4. Immediately try `user` / `password`. Expected:

```text
Account locked. Try again later.
```

5. Wait 5 seconds, then log in with `user` / `password`. Expected: `Login successful!`
6. Enter `exit`, then press `Ctrl+C`.

Inspect the persisted credential file. Use a second terminal while the first session is still running, or run this non-interactive check:

```bash
docker run --rm embedded-step4 bash -lc '/app/generate_hashed_users && printf "user\nbad\n" | /app/login || true; cat /app/hashed_users.txt'
```

Expected `hashed_users.txt` format: `username:salt:hashed_password:counter:lockout_until`.

After one failed `user` login, the `user` counter is `1`. After a successful login, the counter is `0`.

---

## 7. Rubric 6 — disable legacy services

**Working directory:** `project/starter/step5`

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step5"
docker build -t embedded-step5 .
docker rm -f embedded-step5 >/dev/null 2>&1 || true
docker run -d --name embedded-step5 embedded-step5 sleep infinity
docker exec embedded-step5 nmap -sT -p 21,23,513 localhost
docker exec embedded-step5 netstat -tulpn
docker exec embedded-step5 grep 'disable = yes' /etc/xinetd.d/telnet /etc/xinetd.d/ftp /etc/xinetd.d/rlogin
```

Expected `nmap` result:

```text
21/tcp  closed ftp
23/tcp  closed telnet
513/tcp closed login
```

Expected `netstat` result: no listeners on ports 21, 23, or 513.

Leave the `embedded-step5` container running for rubric 7.

---

## 8. Rubric 7 — remove unnecessary code

**Working directory:** repository root

Open [../starter/step5/login.c](../starter/step5/login.c).

Confirm the file no longer contains:

- `debug_mode`
- `check_sensors`
- `compare_values`
- hardcoded `superuser` / `h4rdc0d3d`
- `scanf("%s")`

Then confirm login still works in the running Step 5 container:

```bash
docker exec -i embedded-step5 bash -lc '/app/generate_hashed_users >/dev/null && printf "user\npassword\nexit\n" | /app/login'
```

Expected result: `Login successful!`

When this step is done:

```bash
docker rm -f embedded-step5
```

---

## 9. Rubric 8 — TLS 1.3 and `output.txt`

**Working directory:** `project/starter/step6`

Generate certificates, package the update, then start the server and client:

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step6"
chmod +x generate_certs.sh package_update.sh
./generate_certs.sh
./package_update.sh

docker network rm embedded-net >/dev/null 2>&1 || true
docker network create embedded-net
docker build -t embedded-step6-server ./server
docker build -t embedded-step6-client ./client

docker rm -f server client >/dev/null 2>&1 || true
docker run -d --name server --hostname server --network embedded-net embedded-step6-server
docker run -d --name client --network embedded-net embedded-step6-client sleep infinity
docker exec client /app/client
```

Expected client result:

```text
TLS handshake succeeded using TLSv1.3
File received and saved as received_update.bin
Update accepted: certificate, signature, and checksum verified.
```

Capture the rubric evidence from inside the client container:

```bash
docker exec client sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key'
docker exec client sh -c 'cat received_update.bin | strings'
```

Confirm the `s_client` output shows:

- the server certificate for `CN=server`
- a completed TLS handshake
- `Protocol: TLSv1.3`
- `Verify return code: 0 (ok)`

Confirm `cat received_update.bin | strings` shows update package contents, including `SOFTWAREUPDATE`.

Open [../output.txt](../output.txt) and confirm it contains the same two captures. If you regenerated certificates in this step, recapture `output.txt`:

```bash
cd "$(git rev-parse --show-toplevel)"
{
  echo '===== openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key ====='
  docker exec client sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key'
  echo
  echo '===== cat received_update.bin | strings ====='
  docker exec client sh -c 'cat received_update.bin | strings'
} > project/output.txt
```

Leave `server` and `client` running for rubrics 9 and 10.

---

## 10. Rubric 9 — ZIP contents

**Working directory:** `project/starter/step6`

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step6"
./package_update.sh
unzip -l server/software_update.zip
```

Expected archive contents:

- `software_update.bin`
- `software_update.sig`
- `checksum.txt`
- `software_update.crt`

If you reran `./package_update.sh` after changing the binary, rebuild the server image and restart the containers from rubric 8 before continuing.

---

## 11. Rubric 10 — `verify_update`

**Working directory:** repository root

The client container from rubric 8 should still be running, and `docker exec client /app/client` should already have extracted the package.

```bash
docker exec client /app/verify_update /app/update_extracted /app/rootCA.crt
```

Expected result:

```text
Update accepted: certificate, signature, and checksum verified.
```

Open [../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c) and confirm it:

1. verifies `software_update.crt` against `rootCA.crt`
2. verifies the digital signature of `software_update.bin`
3. verifies the SHA-256 checksum
4. rejects the update if any check fails

---

## 12. Optional full suite

**Working directory:** repository root

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/run_all.sh
```

Expected final line:

```text
All automated tests passed.
```

If this suite regenerates certificates, recapture [../output.txt](../output.txt) with the commands in rubric 8.

---

## 13. Cleanup

**Working directory:** repository root

```bash
docker rm -f server client embedded-step5 step4-lockout >/dev/null 2>&1 || true
docker network rm embedded-net >/dev/null 2>&1 || true
```

---

## 14. PASS/FAIL table

Tick each row after you complete the matching manual step.

| Rubric | Check | Result |
|---|---|---|
| 1 | [../threat_model.md](../threat_model.md) has STRIDE tables for each asset | [ ] PASS  [ ] FAIL |
| 2 | [../user_role_matrix.md](../user_role_matrix.md) has three accounts and at least four functions | [ ] PASS  [ ] FAIL |
| 3 | Step 3 login with `user` / `password` prints `Login successful!` | [ ] PASS  [ ] FAIL |
| 4 | Long username, long password, and long command do not crash Step 4; normal login still works | [ ] PASS  [ ] FAIL |
| 5 | Three failed logins lock `user` for 5 seconds; wait, then login succeeds; `hashed_users.txt` persists the counter | [ ] PASS  [ ] FAIL |
| 6 | Step 5 `nmap` and `netstat` show ports 21, 23, and 513 closed | [ ] PASS  [ ] FAIL |
| 7 | Step 5 `login.c` has no debug or backdoor code, and login still works | [ ] PASS  [ ] FAIL |
| 8 | Client-container `openssl s_client` shows TLS 1.3 and `Verify return code: 0 (ok)`; `received_update.bin` strings include `SOFTWAREUPDATE` | [ ] PASS  [ ] FAIL |
| 9 | `unzip -l` on `software_update.zip` lists the binary, signature, checksum, and certificate | [ ] PASS  [ ] FAIL |
| 10 | `verify_update` accepts the extracted package | [ ] PASS  [ ] FAIL |
