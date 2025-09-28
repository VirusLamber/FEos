# Custom Terminal Kernel System with GRUB Bootloader

This project creates a minimal, terminal-based operating system kernel written in C (with assembler for boot), loaded by GRUB. It includes a simple shell for commands, configurability via code, and a placeholder for downloading packages.

## Features
- Terminal-only kernel (no GUI)
- GRUB bootloader for booting
- Simple shell with commands (help, echo, download placeholder)
- Configurable via kernel.c (e.g., add commands)
- Bootable as an ISO

## Prerequisites
Run on a Linux host (e.g., Ubuntu 20.04+ in WSL2 or VM). Install required tools:
```bash
sudo apt update
sudo apt install gcc nasm binutils grub-pc-bin xorriso make
```

## Build Instructions
1. Compile the kernel: `make`
2. Make `build_new.sh` executable: `chmod +x build_new.sh`
3. Run the build: `./build_new.sh`
   - Output: `custom-kernel.iso`

## Testing
- Use QEMU or VirtualBox VM.
- Boot from the ISO.
- Interact with the terminal shell (type commands like 'help', 'echo hello').

## Customization
- Edit `kernel.c` to add more shell commands or features.
- For real package downloading, implement networking (e.g., add lwIP library).

## Known Bugs
- Backspace handling has visual artifacts (leftover characters) and may prevent further typing after excessive deletion. Report issues on GitHub.
- Arrow key navigation (left/right) may not handle cursor positioning perfectly in all cases.
- Snake game may have minor rendering issues on some emulators.

Please report bugs and issues on [GitHub Issues](https://github.com/VirusLamber/FEos/issues).

## Notes
- Kernel is 32-bit, multiboot compliant.
- 'download' is a placeholder; extend for HTTP client.

## Troubleshooting
- Compile errors: Ensure 32-bit gcc (`gcc-multilib`).
- Boot issues: Check GRUB config.
