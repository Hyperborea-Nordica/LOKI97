## LOKI97 CLI for Windows

This project contains a reference implementation of the LOKI97 block cipher (from Bruce Schneier's “Applied Cryptography” source bundle) and a Windows-friendly command line utility.

### Contents
- `loki97.c`, `loki97.h`: LOKI97 cipher implementation and API
- `loki97_cli.c`: Windows CLI wrapper (ECB/CBC/CFB1, PKCS#7 padding for ECB/CBC)
- `aestest.c`, `aestime.c`, `test_ecb.c`, `test_cbc.c`, `test_cfb1.c`: reference tests/harnesses
- `Makefile`: Unix-style make targets including `loki97_cli`

### Build (Windows)

#### GCC/Clang (MinGW/LLVM)
```powershell
Set-Location C:\proj\schneier\LOKI97
gcc -O2 -o loki97_cli loki97.c loki97_cli.c
```

#### Microsoft Visual C++ (Developer Command Prompt)
```bat
cl /O2 /Fe:loki97_cli.exe loki97.c loki97_cli.c
```

### Build (Unix-like)
```sh
make loki97_cli
```

### Usage
```text
loki97_cli -mode ecb|cbc|cfb1 -enc|-dec -key HEX [-iv HEX] [-in FILE] [-out FILE] [--nopad]

Options:
-mode     ecb | cbc | cfb1
-enc|-dec encrypt or decrypt
-key      32/48/64 hex chars for 128/192/256-bit key
-iv       32 hex chars (128-bit). Required for CBC and CFB1; optional for ECB
-in       input file path (defaults to stdin)
-out      output file path (defaults to stdout)
--nopad   disable PKCS#7 padding for ECB/CBC
```

### Notes
- **Keys:**
  - 32 hex chars → 128-bit
  - 48 hex chars → 192-bit
  - 64 hex chars → 256-bit
- **IV:** 32 hex chars (128-bit). Required for CBC and CFB1. If omitted in ECB, all-zero IV is used internally.
- **Padding (ECB/CBC):**
  - Encrypt: PKCS#7 applied by default. Disable with `--nopad`.
  - Decrypt: PKCS#7 removed by default. Use `--nopad` only if data is block-aligned and unpadded.
- **CFB1:** bit-serial mode; the CLI treats input length as bytes and passes `bytes*8` bits to the cipher.

### Examples (PowerShell)

Encrypt and decrypt a file in CBC mode with PKCS#7:
```powershell
$key = '00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF'
$iv  = '00000000000000000000000000000000'
.\n+loki97_cli -mode cbc -enc -key $key -iv $iv -in plain.bin -out cipher.bin
.
loki97_cli -mode cbc -dec -key $key -iv $iv -in cipher.bin -out plain2.bin
```

ECB without padding (input length multiple of 16):
```powershell
.
loki97_cli -mode ecb -enc -key 00112233445566778899AABBCCDDEEFF -in in.bin -out out.bin --nopad
```

### Quick Self-Test (CBC, PowerShell)
```powershell
Set-Location C:\proj\schneier\LOKI97
$b = New-Object byte[] 1024; (New-Object System.Random).NextBytes($b); [IO.File]::WriteAllBytes('plain.bin', $b)
$key='00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF'
$iv='00000000000000000000000000000000'
.
loki97_cli -mode cbc -enc -key $key -iv $iv -in plain.bin -out cipher.bin
.
loki97_cli -mode cbc -dec -key $key -iv $iv -in cipher.bin -out plain2.bin
$orig=[IO.File]::ReadAllBytes('plain.bin'); $back=[IO.File]::ReadAllBytes('plain2.bin')
($orig.Length -eq $back.Length) -and (@(0..($orig.Length-1)|%{ $orig[$_] -ne $back[$_] })|?{$_}).Count -eq 0
```

### Makefile Targets (Unix-like)
- `make loki97_cli` builds the CLI
- `make` builds reference programs (`aestest`, `aestime`, `test_ecb`, `test_cbc`, `test_cfb1`) as well

### Attribution
LOKI97 by Lawrie Brown, Josef Pieprzyk, and Jennifer Seberry (1997). Original reference code © 1998 Lawrie Brown & ITRACE (UNSW). CLI wrapper added for practical Windows usage.


