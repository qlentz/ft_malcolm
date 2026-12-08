# State of the project — ft_malcolm

Evaluated on 2026-12-08 against `subject/subject.md` (subject version 3). First evaluated at commit 540ecbc; updated after the cleanup commit on the same day.
Method: static review of the code. Nothing was built or run: the code is Linux-only (`AF_PACKET`, `linux/if_packet.h`) and the host is macOS, and no Linux container was available (Docker daemon down), so compilation and the runtime flow are still unverified. The `libft` submodule is a dependency and was not checked out.

## Verdict
The mandatory part is functionally complete and looks correct on paper: argument parsing and order, IPv4/MAC validation, SIGINT handling, raw AF_PACKET socket, interface discovery, waiting for the target's broadcast ARP request for the source IP, and sending one spoofed reply before exiting (§V). Estimated ~90% of the mandatory part. The cosmetic gaps from the first evaluation were fixed in the cleanup commit: the error messages now use the subject's `ft_malcolm: ...` form and echo the offending argument, the status output prints the interface, the detected request's MAC/IP and the subject's "sending"/"sent"/"exiting" lines, and the dead code was removed. The one remaining step before a defense is a runtime test in a Linux VM; the runtime items below stay ❓ because nothing could be compiled or run on this host.

## Mandatory requirements
| # | Requirement (subject §) | Status | Evidence / notes |
|---|---|---|---|
| 1 | Executable named `ft_malcolm` (§V) | ✅ | `Makefile` `NAME = ft_malcolm`. |
| 2 | Written in C, Makefile submitted (§IV) | ✅ | C sources in `src/`, `Makefile` present. |
| 3 | Makefile has the usual rules (§IV) | ✅ | `all`, `clean`, `fclean`, `re` + `$(NAME)` all present; `.PHONY` set. Extra `lib/check/env_*` rules are harmless. |
| 4 | Takes 4 args in the fixed order src ip / src mac / tgt ip / tgt mac (§V) | ✅ | `main.c:63` rejects `ac != 5`; `setup.c:38-46` maps `av[1]=source_ip, av[2]=source_mac, av[3]=target_ip, av[4]=target_mac`. |
| 5 | Manage a simple IPv4 address only (§V) | ✅ | `inet_pton(AF_INET, …)` in `setup.c:40-41`. |
| 6 | Validate the IP addresses (§V example) | ✅ | `inet_pton` rejects malformed IPs; `parse_user_inputs` / `ip_error` (`setup.c:38,52`) now print `ft_malcolm: unknown host or invalid IP address: (<arg>).`, echoing the bad value, distinct from the MAC error. Matches the §V example. |
| 7 | Validate the MAC addresses (§V example) | ✅ | `mac_string_to_bytes` (`mac_addr.c:25`) enforces length 17, hex digits and `:` separators; `mac_error` (`setup.c:44`) prints `ft_malcolm: invalid mac address: (<arg>)`. Matches the §V example. |
| 8 | Exit cleanly on Ctrl+C (§V) | ✅ | `sigaction(SIGINT)` (`main.c:29-41`) sets a stop flag; `SO_RCVTIMEO` 1s (`setup.c:26-34`) lets the wait loop (`main.c:43-56`) poll the flag; `EINTR`/`EAGAIN` handled in `net.c:51-57`. |
| 9 | Wait for the target's broadcast ARP request for the source IP, then send one reply and exit (§V) | ✅ | `is_arp_request` (`arp.c:29`) requires broadcast dest + ARP REQUEST; `is_arp_target` (`arp.c:42`) matches sender mac==target_mac, sender_ip==target_ip, requested target_ip==source_ip; `main.c:78-81` sends once then closes and returns 0. |
| 10 | Reply advertises source IP with spoofed source MAC to the target (§V) | ✅ | `create_arp_reply` (`reply.c:15-29`) sets `sender_ip=source_ip`, `sender_mac=source_mac`, dest=target; `sendto` via `AF_PACKET`/`sll_ifindex` (`reply.c:47-61`). |
| 11 | Careful error handling, never crash (segv/bus/double free) (§IV) | ❓ | No obvious fault in static review: bounds-checked buffers, size checks before `memcpy` (`net.c:30`), timeouts, return-value checks everywhere. Cannot confirm no-crash without running in a VM. |
| 12 | Only the allowed functions (§IV) | ✅ | All external calls are in the allowed set (`socket/setsockopt/sendto/recvfrom/inet_pton/inet_ntop/if_nametoindex/getifaddrs/freeifaddrs/sigaction/close/htons/ntohs/strerror/printf`) plus `dprintf` and `sprintf`, both "printf and its family"; no raw libc `mem*/str*` (all via `ft_`). Justify `dprintf`/`sprintf` at defense to be safe. |
| 13 | At most one global variable (§IV) | ✅ | No file-scope global; a single function-local `static` stop flag in `stop_flag()` (`main.c:15-20`). Within the allowance. |
| 14 | Whole project done in a VM, Linux kernel > 3.14 (§IV, §VII) | ❓ | Code is Linux-only (`AF_PACKET`, `linux/if_packet.h`, `netinet/if_ether.h`), so it implies a Linux host; actual VM/kernel is an environment fact not visible in the repo. |
| 15 | Output as in the worked example (§V) | ✅ | Now prints `Found available interface: <name>` (`interface.c:54`), `An ARP request has been broadcast.` with the request's MAC and IP (`arp.c:42`), `Now sending an ARP reply…` and `Sent an ARP reply packet…` (`reply.c`), and `Exiting program...` (`main.c`). Matches the §V order (plus a harmless extra `Waiting for ARP request…` line before the request arrives). Not yet confirmed on a real exchange (runtime). |

## Bonus
No bonus work implemented. The subject lists decimal IPv4 notation, hostname resolution, and a verbose packet-print mode (§VI). The abandoned verbose-mode stub (`src/helpers.c`) was removed in the cleanup. Per §VI, bonus is assessed only if the mandatory part is PERFECT.

## Submission and repository
- Turn-in layout: `Makefile`, `includes/` (`ft_malcolm.h`, `arp.h`), `src/` (7 `.c`, all in the Makefile `SRCS`), `subject/`, `README.md`, `test_env/`, `tests/`, and the `libft` submodule via `.gitmodules` (points to the author's own GitHub).
- No build artifacts committed: no `*.o`, `*.d`, `*.a`, or `ft_malcolm` binary are tracked (`.gitignore` covers them).
- `libft` is a submodule and is not checked out in this working tree; an evaluator must clone with `--recursive` (documented in `README.md`). The `Makefile` also auto-runs `git submodule update --init` on build.
- Extra, non-subject files present (allowed, but not part of the required deliverable, and the subject says to double-check file/folder names): `README.md`, `test_env/` (Docker demo: `Dockerfile`, `docker-compose.yml`, `attacker_entrypoint.sh`, `DEMO.md`, `VERIFICATION.md`), and `tests/*.py`.

## Issues spotted in the code
Resolved in the cleanup commit:
- Dead code removed: `src/helpers.c` (the incomplete `print_arp_packet` verbose stub) and the unused `is_valid_mac_address` / `mac_equal` in `mac_addr.c`, with their declarations dropped from `includes/ft_malcolm.h`. `mac_bytes_to_string` is kept and is now used to print the request's MAC.
- Validation errors now distinguish IP from MAC and echo the offending argument in the subject's `ft_malcolm: …` form (`setup.c`), replacing the single generic `Error: …`.
- Console output aligned with the §V example (interface line at startup, request MAC/IP, "Now sending…", "Sent…", "Exiting program…").

Still open (not subject violations):
- `Makefile` — `$(LIBFT_A): $(LIBFT)/Makefile FORCE` re-enters `make -C libft` on every build; the refreshed `libft.a` timestamp can force an unnecessary relink of `ft_malcolm`. Left as-is to avoid changing build behaviour; just churn.
- No `getuid` pre-check: without `sudo` the raw socket fails with a bare `socket: Operation not permitted` rather than a friendly message. `getuid` is allowed but not required.

## Next steps
1. Build and run in a Linux VM (kernel > 3.14) as root: confirm it compiles clean under `-Wall -Wextra -Werror`, perform one real ARP-request/reply exchange, and check no crash and that the target's ARP table is poisoned (covers #11, #14, and the §V flow). This is the only step the cleanup could not do on this host.
2. On that run, eyeball the output against the §V example now that the status lines and error messages were aligned.
3. Decide whether to keep `test_env/` and `tests/` in the turn-in repo or move them aside, and confirm `libft` clones correctly with `--recursive` on a fresh checkout.
4. Only after the mandatory part is perfect, consider the §VI bonuses (decimal IPv4 input, hostname resolution, verbose mode).

Done in the cleanup commit: dead code removed, error messages and status output aligned with §V (see "Issues spotted").
