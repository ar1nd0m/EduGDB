#!/usr/bin/env python3
"""
EduGDB — Python Debugger Frontend
Launches the C emulator in debug mode and provides a clean interactive UI.
"""

import subprocess
import sys
import os

BANNER = """
╔══════════════════════════════════════════════════════╗
║           EduGDB  —  Toy CPU Debugger UI             ║
║         C Emulator + Python Frontend                 ║
╚══════════════════════════════════════════════════════╝
"""

HELP = """
Commands:
  s  / step          — Execute one instruction
  r  / run           — Run until HLT or YIELD
  d  / dump          — Show registers & flags
  m  / mem  <hex>    — Dump 16 bytes at address (hex)
  t  / tasks         — Show OS task table (OS mode only)
  h  / help          — Show this help
  q  / quit          — Exit
"""


def send(proc, cmd: str) -> str:
    """Send a command to the C process and collect the response.

    NOTE: the C program's prompt "(gdb) " is printed WITHOUT a trailing
    newline, so we cannot use readline() to detect it — readline() blocks
    until it sees '\\n', which never arrives for the prompt itself.
    Instead we read character-by-character and stop once the buffer ends
    with the prompt string.
    """
    proc.stdin.write(cmd + "\n")
    proc.stdin.flush()

    buf = []
    while True:
        ch = proc.stdout.read(1)
        if not ch:
            break
        buf.append(ch)
        joined = "".join(buf)
        if joined.endswith("(gdb) "):
            break

    return "".join(buf)

    return "\n".join(lines)


def print_response(resp: str):
    # strip the trailing "(gdb) " prompt artifact before printing
    if resp.endswith("(gdb) "):
        resp = resp[: -len("(gdb) ")]
    for line in resp.splitlines():
        # colour-code key lines
        if "PC=" in line or "R0=" in line:
            print(f"  \033[96m{line}\033[0m")
        elif "[HALTED]" in line:
            print(f"  \033[91m{line}\033[0m")
        elif "[YIELD]" in line:
            print(f"  \033[93m{line}\033[0m")
        elif "[SYSCALL]" in line:
            print(f"  \033[92m{line}\033[0m")
        elif line.strip():
            print(f"  {line}")


def run_debugger(binary: str):
    print(BANNER)

    if not os.path.exists(binary):
        print(f"[ERROR] Binary '{binary}' not found. Run 'make' first.")
        sys.exit(1)

    proc = subprocess.Popen(
        [binary, "--debug"],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        bufsize=1,
    )

    # drain startup output until first prompt
    buf = []
    while True:
        ch = proc.stdout.read(1)
        if not ch:
            break
        buf.append(ch)
        joined = "".join(buf)
        if joined.endswith("(gdb) "):
            # print startup lines (skip the raw prompt)
            startup = joined[: joined.rfind("(gdb) ")].strip()
            if startup:
                print(startup)
            break

    print(HELP)

    aliases = {
        "s": "s", "step": "s",
        "r": "r", "run": "r",
        "d": "d", "dump": "d",
        "h": "help",
        "q": "q", "quit": "q",
    }

    while True:
        try:
            raw = input("\033[1;33m(edugdb) \033[0m").strip()
        except (EOFError, KeyboardInterrupt):
            print()
            break

        if not raw:
            continue

        parts = raw.split()
        cmd   = aliases.get(parts[0].lower(), parts[0])

        if cmd == "q":
            print("Goodbye.")
            proc.stdin.write("q\n")
            proc.stdin.flush()
            break

        elif cmd == "help":
            print(HELP)
            continue

        elif cmd == "m" or parts[0].lower() in ("mem", "m"):
            addr_str = parts[1] if len(parts) > 1 else "0"
            c_cmd = f"m {addr_str}"
            resp  = send(proc, c_cmd)
            print_response(resp)

        elif cmd in ("s", "r", "d"):
            resp = send(proc, cmd)
            print_response(resp)

            if "[HALTED]" in resp:
                print("\n  \033[91mCPU halted. No more instructions.\033[0m")
                break

        else:
            print(f"  Unknown command '{raw}'. Type 'h' for help.")

    proc.terminate()


def run_os_mode(binary: str):
    """Run the emulator in OS mode and pretty-print the output."""
    print(BANNER)
    print("  OS Mode — cooperative scheduler with 3 tasks\n")

    if not os.path.exists(binary):
        print(f"[ERROR] Binary '{binary}' not found. Run 'make' first.")
        sys.exit(1)

    result = subprocess.run([binary], capture_output=True, text=True)
    output = result.stdout + result.stderr

    for line in output.splitlines():
        if "[OS]" in line:
            print(f"\033[95m{line}\033[0m")
        elif "[SYSCALL]" in line:
            print(f"\033[92m{line}\033[0m")
        elif "Context switch" in line:
            print(f"\033[96m{line}\033[0m")
        elif "halted" in line or "DONE" in line:
            print(f"\033[91m{line}\033[0m")
        elif "yielded" in line or "YIELD" in line:
            print(f"\033[93m{line}\033[0m")
        elif "─" in line or "═" in line:
            print(f"\033[90m{line}\033[0m")
        else:
            print(line)


if __name__ == "__main__":
    binary = "./edugdb"

    if len(sys.argv) > 1 and sys.argv[1] == "--os":
        run_os_mode(binary)
    else:
        run_debugger(binary)
