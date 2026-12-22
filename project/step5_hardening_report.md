# Step 5 Hardening Report

## Environment

- Docker Desktop 4.103.0, engine 29.10.2, `linux/arm64`
- Base image: `gcc:latest` (Debian trixie)
- Scan tools: `nmap` and `netstat`

## Initial service scan

The original Step 5 Dockerfile did not build on the current `gcc:latest` image:

```text
E: Package 'rsh-server' has no installation candidate
```

`proftpd` also had no installation candidate. A baseline image was therefore built with the closest available legacy services (`telnetd`, `vsftpd`, `xinetd`) and the original enabled service definitions. The original xinetd files used CRLF line endings, which prevented xinetd from parsing them until the line endings were converted.

Baseline `netstat -tulpn`:

```text
Active Internet connections (only servers)
Proto Recv-Q Send-Q Local Address           Foreign Address         State       PID/Program name
tcp        0      0 0.0.0.0:21              0.0.0.0:*               LISTEN      18/vsftpd
tcp        0      0 0.0.0.0:23              0.0.0.0:*               LISTEN      149/xinetd
```

Baseline `nmap -sT -p 21,23,513 localhost`:

```text
PORT    STATE  SERVICE
21/tcp  open   ftp
23/tcp  open   telnet
513/tcp closed login
```

## Identified legacy services

| Service | Port | Baseline status | Notes |
|---|---|---|---|
| FTP | 21 | Open | Started by the original independent FTP daemon command |
| Telnet | 23 | Open | Enabled in `telnetd` with `disable = no` |
| Rlogin | 513 | Closed | Configured, but `rsh-server` / `in.rlogind` is unavailable on this Debian release |

These services transmit credentials or session data without modern transport protection and are unnecessary for the login application.

## Configuration changes

- Set `disable = yes` in `starter/step5/telnetd`, `starter/step5/ftpd`, and `starter/step5/rlogind`.
- Converted service files to Unix line endings so the configuration is parsed correctly.
- Stopped starting xinetd and the standalone FTP daemon.

## Dockerfile changes

Removed:

- `telnetd`, `proftpd`, `rsh-server`, `openbsd-inetd`, `xinetd`, and related legacy packages
- `CMD` that started xinetd and `proftpd`

Kept or added:

- `libssl-dev` to compile the secured login application
- `nmap` and `net-tools` so the hardened image can be scanned
- compilation of `login.c`, `hash_utils.c`, and `generate_hashed_users.c`
- `CMD ["/bin/bash", "/app/start.sh"]`

## Unnecessary code removed

From `starter/step5/login.c`:

- hardcoded `superuser` / `h4rdc0d3d` backdoor
- unused `debug_mode()`
- unused `check_sensors()`
- unused `compare_values()`
- unreachable `check_sensors()` call after `return`
- plaintext `users.txt` authentication
- unsafe `scanf("%s")` and unbounded `strcpy()`

The Step 5 login program now uses the secured Step 4 authentication and lockout implementation.

## Final service scan

Hardened `netstat -tulpn`:

```text
Active Internet connections (only servers)
Proto Recv-Q Send-Q Local Address           Foreign Address         State       PID/Program name
```

Hardened `nmap -sT -p 21,23,513 localhost`:

```text
PORT    STATE  SERVICE
21/tcp  closed ftp
23/tcp  closed telnet
513/tcp closed login
```

Package check inside the hardened container:

```text
no legacy service packages
```

Disabled configuration:

```text
/etc/xinetd.d/telnet:    disable = yes
/etc/xinetd.d/ftp:    disable = yes
/etc/xinetd.d/rlogin:    disable = yes
```

## Verification results

- Hardened image builds successfully.
- FTP, Telnet, and rlogin are not listening.
- Login still succeeds for `user` / `password`.
- `login.c` no longer contains debug functions, hardcoded credentials, or `scanf`.
- Only the required login application remains active.
