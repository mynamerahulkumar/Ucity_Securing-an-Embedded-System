# Rubric Compliance Report

| Rubric No. | Criterion | Implementation Files | Test Evidence | Status |
|---|---|---|---|---|
| 1 | STRIDE threat model | [threat_model.md](threat_model.md) | Document review: five assets, STRIDE tables, threats and mitigations | PASS |
| 2 | User role matrix | [user_role_matrix.md](user_role_matrix.md) | Document review: three accounts, five functions, least-privilege rationale | PASS |
| 3 | Secure password storage | [starter/step3/login.c](starter/step3/login.c), [starter/step3/hash_utils.c](starter/step3/hash_utils.c), [starter/step3/generate_hashed_users.c](starter/step3/generate_hashed_users.c), [starter/step3/Dockerfile](starter/step3/Dockerfile), [starter/step3/start.sh](starter/step3/start.sh) | [test_results.md](test_results.md) P1-P8 | PASS |
| 4 | Buffer overflow protection | [starter/step4/login.c](starter/step4/login.c) | [test_results.md](test_results.md) B1-B5 | PASS |
| 5 | Login lockout | [starter/step4/login.c](starter/step4/login.c), [starter/step4/generate_hashed_users.c](starter/step4/generate_hashed_users.c) | [test_results.md](test_results.md) L1-L7 | PASS |
| 6 | Disable legacy services | [starter/step5/Dockerfile](starter/step5/Dockerfile), [starter/step5/telnetd](starter/step5/telnetd), [starter/step5/ftpd](starter/step5/ftpd), [starter/step5/rlogind](starter/step5/rlogind), [step5_hardening_report.md](step5_hardening_report.md) | nmap/netstat results in the hardening report and H1-H3 | PASS |
| 7 | Remove unnecessary code | [starter/step5/login.c](starter/step5/login.c) | Compilation succeeded; H4-H5; debug/backdoor code removed | PASS |
| 8 | Secure TLS communication | [starter/step6/server/server.c](starter/step6/server/server.c), [starter/step6/client/client.c](starter/step6/client/client.c), [starter/step6/generate_certs.sh](starter/step6/generate_certs.sh), [output.txt](output.txt) | [output.txt](output.txt) shows server certificate, TLS 1.3, verify OK, and received update strings | PASS |
| 9 | Secure software update | [starter/step6/package_update.sh](starter/step6/package_update.sh), `starter/step6/server/software_update.zip` | Archive contains binary, signature, checksum, and certificate | PASS |
| 10 | Software update verification | [starter/step6/client/verify_update.c](starter/step6/client/verify_update.c) | [test_results.md](test_results.md) U1-U10 | PASS |

All 10 rubric criteria passed with implementation and observed test evidence.
