# Simplified Threat Model

This threat model covers the embedded-device architecture used in this project: field devices collect operational data, authenticate local users, store configuration, and receive software updates from a central server.

## Assets

1. Embedded device
2. Central server
3. User credentials
4. Device configuration
5. Software update package

Each asset is reviewed with STRIDE. Categories that do not apply in this architecture are marked N/A.

## 1. Embedded device

| STRIDE category | Threat | Mitigation |
|---|---|---|
| Spoofing | An attacker impersonates a legitimate device when talking to the central server and injects false telemetry. | Require mutual TLS 1.3 with unique device certificates issued by the project root CA. |
| Tampering | Local malware or a physical attacker modifies device firmware or runtime files. | Verify signed software updates before installation and restrict write access to system files. |
| Repudiation | An operator denies changing device state because actions are not logged. | Record authenticated login and configuration actions with username and timestamp. |
| Information Disclosure | Debug services or leftover legacy daemons expose device data on the network. | Disable Telnet, FTP, and rlogin, and keep only required application services. |
| Denial of Service | Repeated login attempts or malformed input crash the device login process. | Enforce per-user lockout after three failed attempts and reject oversized input safely. |
| Elevation of Privilege | A low-privilege user reaches administrator functions through leftover debug code or a buffer overflow. | Remove debug-only code, apply least privilege, and replace unsafe input functions. |

## 2. Central server

| STRIDE category | Threat | Mitigation |
|---|---|---|
| Spoofing | A rogue host pretends to be the update server and offers a malicious package to devices. | Devices verify the server certificate against the root CA and check the hostname `server`. |
| Tampering | An attacker alters the update archive while it is stored on or transferred from the server. | Sign the software binary, publish a SHA-256 checksum, and transfer the archive only over TLS 1.3. |
| Repudiation | Server operators cannot prove which update package was published. | Keep signed archives, checksums, and certificate metadata for each released package. |
| Information Disclosure | The server private key or update-signing key is copied onto devices or into client images. | Keep CA and signing private keys off client containers; distribute only public certificates. |
| Denial of Service | Unauthenticated clients open many TLS connections and exhaust server resources. | Require a valid client certificate before serving an update and limit the listening service to port 8443. |
| Elevation of Privilege | A compromised client certificate is accepted as a server or signing identity. | Use separate certificates and extended key usages for server, client, and software-update roles. |

## 3. User credentials

| STRIDE category | Threat | Mitigation |
|---|---|---|
| Spoofing | An attacker logs in with a stolen or guessed password. | Store salted password hashes, reject unknown users, and lock an account after three failed attempts. |
| Tampering | An attacker edits `hashed_users.txt` to replace a hash or reset a lockout counter. | Restrict credential-file permissions to owner read/write and update the file atomically. |
| Repudiation | Failed or successful logins cannot be attributed because authentication events are not recorded. | Log authentication outcomes without writing passwords or hashes. |
| Information Disclosure | Plaintext passwords in `login.c` or `users.txt` are recovered from source, images, or backups. | Remove hardcoded passwords, keep `users.txt` as development-only input, and authenticate only against salted hashes. |
| Denial of Service | An attacker locks every account by sending repeated bad passwords. | Apply lockout per user for five seconds rather than disabling the whole login service. |
| Elevation of Privilege | A hardcoded `superuser` backdoor grants administrator access without a stored credential. | Delete hardcoded credential checks and require every account to exist in the hashed credential file. |

## 4. Device configuration

| STRIDE category | Threat | Mitigation |
|---|---|---|
| Spoofing | An unauthorized user claims to be a system administrator and changes device settings. | Authenticate users and authorize configuration changes only for the System Administrator role. |
| Tampering | Configuration values are modified in transit or on disk without detection. | Allow configuration changes only after authenticated login and protect configuration files with restrictive permissions. |
| Repudiation | A configuration change cannot be traced to the account that made it. | Associate configuration writes with the authenticated username. |
| Information Disclosure | Device Viewer or Device Operator accounts can read sensitive configuration they do not need. | Follow least privilege: Data Viewer can view collected data only; configuration remains administrator-only. |
| Denial of Service | Invalid configuration input crashes the device or disables collection. | Validate configuration input length and type before applying changes. |
| Elevation of Privilege | A Device Operator uses a configuration command path to update software or disable devices. | Separate configuration, update, and disable permissions in the role matrix. |

## 5. Software update package

| STRIDE category | Threat | Mitigation |
|---|---|---|
| Spoofing | An attacker publishes an update that appears to come from the vendor. | Require `software_update.crt` to chain to the trusted root CA and use a dedicated update-signing key. |
| Tampering | The binary is modified after signing, or the checksum file is replaced. | Verify the digital signature and recompute the SHA-256 checksum on the client before accepting the update. |
| Repudiation | The publisher later denies releasing a particular binary. | Keep the signed archive, checksum, and update certificate together in `software_update.zip`. |
| Information Disclosure | The update-signing private key is shipped to devices, allowing anyone to forge packages. | Store `software_update.key` only on the signing host; clients receive the certificate, signature, checksum, and binary. |
| Denial of Service | A truncated or corrupt archive is accepted and bricks the device during install. | Reject missing files, corrupt archives, and failed verification; do not execute or install a rejected binary. |
| Elevation of Privilege | A valid TLS session is treated as proof that the payload is authentic, so a compromised server can push unsigned code. | Treat TLS as transport protection only; still verify certificate, signature, and checksum on the client. |
