# State of the project — ft_malcolm

Evaluated on 2026-12-08 against `subject/subject.md` (subject version 3), at commit 540ecbc.
Method: static review of the code; nothing was built or run. Only cheap read-only checks (grep for called functions against the allowed list, `git ls-files`). The `libft` submodule was intentionally left uninitialized, so it was not inspected and the project was not compiled.

## Verdict
The mandatory part is functionally complete and looks correct on paper: argument parsing and order, IPv4/MAC validation, SIGINT handling, raw AF_PACKET socket, interface discovery, waiting for the target's broadcast ARP request for the source IP, and sending one spoofed reply before exiting (§V). Estimated ~90% of the mandatory part. The remaining gaps are cosmetic: the console output and the error messages do not match the subject's worked example (no printed request MAC/IP, generic `Error: ...` strings instead of the subject's `ft_malcolm: ...` form), plus some dead code. It should pass a human defense once a runtime test is done in a Linux VM; no functional blocker was found in static review. Biggest unknowns are runtime-only (actual packet exchange, no-crash guarantee) and the uncompiled `libft`.

## Mandatory requirements
| # | Requirement (subject §) | Status | Evidence / notes |
|---|---|---|---|
| 1 | Executable named `ft_malcolm` (§V) | ✅ | `Makefile` `NAME = ft_malcolm`. |
| 2 | Written in C, Makefile submitted (§IV) | ✅ | C sources in `src/`, `Makefile` present. |
| 3 | Makefile has the usual rules (§IV) | ✅ | `all`, `clean`, `fclean`, `re` + `$(NAME)` all present; `.PHONY` set. Extra `lib/check/env_*` rules are harmless. |
| 4 | Takes 4 args in the fixed order src ip / src mac / tgt ip / tgt mac (§V) | ✅ | `main.c:63` rejects `ac != 5`; `setup.c:38-46` maps `av[1]=source_ip, av[2]=source_mac, av[3]=target_ip, av[4]=target_mac`. |
| 5 | Manage a simple IPv4 address only (§V) | ✅ | `inet_pton(AF_INET, …)` in `setup.c:40-41`. |
| 6 | Validate the IP addresses (§V example) | 🟡 | `inet_pton` rejects malformed IPs, but on failure `main.c:66` prints a single generic `Error: Wrong IP(s) or MAC(s)`; the subject example wants `ft_malcolm: unknown host or invalid IP address: (…)` echoing the bad value and distinct from the MAC error. |
| 7 | Validate the MAC addresses (§V example) | 🟡 | `mac_string_to_bytes` (`mac_addr.c:25`) enforces length 17, hex digits, and `:` separators — strict and correct. Same generic error message as #6; subject shows `ft_malcolm: invalid mac address: (…)`. |
| 8 | Exit cleanly on Ctrl+C (§V) | ✅ | `sigaction(SIGINT)` (`main.c:29-41`) sets a stop flag; `SO_RCVTIMEO` 1s (`setup.c:26-34`) lets the wait loop (`main.c:43-56`) poll the flag; `EINTR`/`EAGAIN` handled in `net.c:51-57`. |
| 9 | Wait for the target's broadcast ARP request for the source IP, then send one reply and exit (§V) | ✅ | `is_arp_request` (`arp.c:29`) requires broadcast dest + ARP REQUEST; `is_arp_target` (`arp.c:42`) matches sender mac==target_mac, sender_ip==target_ip, requested target_ip==source_ip; `main.c:78-81` sends once then closes and returns 0. |
| 10 | Reply advertises source IP with spoofed source MAC to the target (§V) | ✅ | `create_arp_reply` (`reply.c:15-29`) sets `sender_ip=source_ip`, `sender_mac=source_mac`, dest=target; `sendto` via `AF_PACKET`/`sll_ifindex` (`reply.c:47-61`). |
| 11 | Careful error handling, never crash (segv/bus/double free) (§IV) | ❓ | No obvious fault in static review: bounds-checked buffers, size checks before `memcpy` (`net.c:30`), timeouts, return-value checks everywhere. Cannot confirm no-crash without running in a VM. |
| 12 | Only the allowed functions (§IV) | ✅ | All external calls are in the allowed set (`socket/setsockopt/sendto/recvfrom/inet_pton/inet_ntop/if_nametoindex/getifaddrs/freeifaddrs/sigaction/close/htons/ntohs/strerror/printf`) plus `dprintf` and `sprintf`, both "printf and its family"; no raw libc `mem*/str*` (all via `ft_`). Justify `dprintf`/`sprintf` at defense to be safe. |
| 13 | At most one global variable (§IV) | ✅ | No file-scope global; a single function-local `static` stop flag in `stop_flag()` (`main.c:15-20`). Within the allowance. |
| 14 | Whole project done in a VM, Linux kernel > 3.14 (§IV, §VII) | ❓ | Code is Linux-only (`AF_PACKET`, `linux/if_packet.h`, `netinet/if_ether.h`), so it implies a Linux host; actual VM/kernel is an environment fact not visible in the repo. |
| 15 | Output as in the worked example (§V) | 🟡 | Program prints simplified lines (`Waiting for ARP request…`, `ARP request received`, `ARP reply sent.`). It does NOT print the request's MAC/IP, nor the subject's `Found available interface:`, `Now sending an ARP reply…`, or `Exiting program…`. The example is illustrative, but a strict evaluator may expect the request details to be shown. |

## Bonus
No bonus work implemented. The subject lists decimal IPv4 notation, hostname resolution, and a verbose packet-print mode. `src/helpers.c:print_arp_packet` looks like an abandoned start of the verbose mode: it formats sender/target IPs into local buffers but never prints them, is not referenced anywhere, and is not even in the Makefile `SRCS`, so it is not compiled. Per §VI, bonus is assessed only if the mandatory part is PERFECT.

## Submission and repository
- Turn-in layout: `Makefile`, `includes/` (`ft_malcolm.h`, `arp.h`), `src/` (7 compiled `.c` + the uncompiled `helpers.c`), `subject/`, `README.md`, `test_env/`, `tests/`, and the `libft` submodule via `.gitmodules` (points to the author's own GitHub). Working tree is clean and up to date with `origin/master`.
- No build artifacts committed: no `*.o`, `*.d`, `*.a`, or `ft_malcolm` binary are tracked (`.gitignore` covers them).
- `libft` is a submodule and is not checked out in this working tree; an evaluator must clone with `--recursive` (documented in `README.md`). The `Makefile` also auto-runs `git submodule update --init` on build.
- Extra, non-subject files present (allowed, but not part of the required deliverable, and the subject says to double-check file/folder names): `README.md`, `test_env/` (Docker demo: `Dockerfile`, `docker-compose.yml`, `attacker_entrypoint.sh`, `DEMO.md`, `VERIFICATION.md`), `tests/*.py`, and `src/helpers.c`.

## Issues spotted in the code
- `src/helpers.c:15-30` — `print_arp_packet` computes `sender_ip`/`target_ip` but never prints or returns them: dead, incomplete function. It is also absent from the Makefile `SRCS`, so it is not built.
- `src/mac_addr.c:46-71` — `mac_bytes_to_string`, `is_valid_mac_address`, and `mac_equal` are defined but never called (dead code).
- `src/main.c:66` / `src/setup.c` — a single generic validation error (`Error: Wrong IP(s) or MAC(s)`) instead of the subject's distinct IP vs MAC messages that echo the offending value (§V examples).
- Console output deviates from the §V example: the detected ARP request's MAC/IP are never printed, and several example lines are missing (interface-found at startup, "Now sending…", "Exiting program…").
- `Makefile` — `$(LIBFT_A): $(LIBFT)/Makefile FORCE` re-enters `make -C libft` on every build; the refreshed `libft.a` timestamp can force an unnecessary relink of `ft_malcolm` each time. Not a subject violation, just churn.
- No `getuid` pre-check: the program needs root for the raw socket. Run without `sudo`, it fails with a bare `socket: Operation not permitted` rather than a friendly message. `getuid` is allowed but not required.

## Next steps
1. Build and run in a Linux VM (kernel > 3.14) as root and perform one real ARP-request/reply exchange to confirm no crash and that the target's ARP table is poisoned (covers #11, #14, and the actual §V flow).
2. Align the error messages with the subject: distinguish invalid IP vs invalid MAC and echo the offending argument (`ft_malcolm: unknown host or invalid IP address: (…)` / `ft_malcolm: invalid mac address: (…)`).
3. Print the detected request's MAC and IP, and add the example's status lines (interface found, sending reply, exiting) to match §V output.
4. Remove or wire up the dead code (`helpers.c` verbose printer; unused `mac_addr.c` helpers) to keep the turn-in clean, or finish `print_arp_packet` as the verbose bonus once mandatory is perfect.
5. Decide whether to keep `test_env/` and `tests/` in the turn-in repo or move them aside, and confirm `libft` clones correctly with `--recursive` on a fresh checkout.
6. Only after the mandatory part is perfect, consider the §VI bonuses (decimal IPv4 input, hostname resolution, verbose mode).
