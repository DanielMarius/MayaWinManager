# RustXNG and Maya Agent SSH audit

## Result

Maya Agent, using the live Maya Qwen model and the revised native SSH tool in a headless acceptance harness, installed RustXNG on GligorHome. The operator reviewed each proposed command and provided corrections. The live Manager window was left open and its running executable was not replaced.

The official RustXNG v1.4.1 Linux GNU build could not run on this host because it requires a newer glibc. Maya switched to the official static musl build. The running file is `/opt/rustxng/rustxng-musl`, SHA256 `d1e711404fc03f0cbdbfd7c6f2b6090614655132fbc660a6fdfa6607700623c1`. The original process ran as `dani`, PID 10423, listening on `127.0.0.1:9999`. This was not reachable from the LAN. The log and PID file are in `/opt/rustxng`. The failed GNU binary and its evidence remain there.

Independent checks returned `/healthz` = OK, `/readyz` ready = true with 39 engines, and a real JSON search returned 2 results with 1 unresponsive engine in the final check. Search results and upstream availability can vary. The process is detached with nohup and is not installed as a boot service. No firewall or system service changes were made.

## Failure and repair

The earlier RustXNG chat had no usable SSH target or enabled host tool. Its key-only path could not authenticate using the supplied password, and its attempt to install Posh-SSH failed. It could not perform the required sudo step. It also treated some tool output as success without checking the actual command exit status.

The native tool now supports OpenSSH keys or a password held in Windows Credential Manager, optional Linux sudo through stdin, strict known-host checking, Windows PowerShell remote commands, and nonzero exit propagation. The settings page offers the platform, authentication, target and starting directory. The SSH directory is a starting point, not a sandbox. The same saved password is used for sudo when requested, so a separate sudo password is not supported. The host key must already be in known_hosts. The target currently accepts a private IPv4 address with the default SSH port.

A real SSH call and an intentional failing command were tested with the final signed worker. The former succeeded and the latter returned failure. The 21 native regression groups passed. The signed candidate is at `builds/WinManager/rev36-build-f65cdb24bd4443e1b8e2c398b6aa291d/.build-20261224-161529-205-784012` under WinManager. Its three application executables verified with the local signing identity. The open Manager still runs the older build. Replacing the protected production executables was denied in this session, and no existing process was stopped or restarted.

## Agent supervision

Maya proposed the SSH commands using its actual model and received the real results. The operator rejected unsafe proposed cleanup and a shell-redirection expression that could write outside the target. Maya was guided to use the musl binary, verify checksums, and correct its report when it confused the GNU and musl executions. The final process and endpoints were independently verified through the new native SSH worker.

## Plugins and skills

The external catalog has eight plugin groups: broker-media, desktop, github, huggingface, mail-archive, vision, web-research and workspace. Its 41 skill directories include browser research, code review, bug investigation, GitHub and Hugging Face research, log analysis, source verification, video analysis and workspace orientation. The saved Manager preferences selected 29 skills, with web search, local tools and desktop enabled. The host-tools switch was off and no SSH target was configured in those saved preferences. There were no configured MCP servers. The catalog manifests and skills are descriptions and guidance, and do not by themselves install external services or grant credentials. No additional third-party plugin was installed for this repair.

For future remote work, enable System and local connections and configure the target, verified host key, authentication and starting directory. Prefer a dedicated SSH key and least-privilege account. Add a dedicated sudo credential option if hosts use different passwords, a host-profile selector for multiple machines, and persistent service management only when the user explicitly authorizes it. Keep independent endpoint and exit-status checks for each installation.

## Rev 41 LAN and production verification

- Restarted only the identified RustXNG process on GligorHome with `--bind 192.168.1.123 --port 9999`. The current process was PID 3062 at verification. No firewall rules were changed.
- From Windows, `http://192.168.1.123:9999/healthz` and `/readyz` returned HTTP 200, and a real JSON search returned results. The service is detached, not registered to start at boot. Restrict it to a trusted LAN.
- Maya Agent in the live Manager completed `ssh_connect` and `ssh_exec` against TheMechanic. Passwordless login was verified. The remote OS reported Armbian and the default locale was `en_US.UTF-8`. No system locale change was necessary.
- Rev 41 is published in the main `WinManager` directory. Its three executables have matching SHA-256 hashes and valid local Authenticode signatures. All 21 native regression groups passed.
