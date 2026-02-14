## LOKI97 CLI для Windows

Проект содержит эталонную реализацию блочного шифра LOKI97 (из пакета исходников Брюса Шнайера «Applied Cryptography») и удобную консольную утилиту для Windows.

### Содержимое

- `loki97.c`, `loki97.h` — реализация и API шифра LOKI97
- `loki97_cli.c` — обёртка CLI для Windows (ECB/CBC/CFB1, padding PKCS#7 для ECB/CBC)
- `aestest.c`, `aestime.c`, `test_ecb.c`, `test_cbc.c`, `test_cfb1.c` — тестовые программы
- `Makefile` — цели make для сборки, в том числе `loki97_cli`

### Сборка (Windows)

#### GCC/Clang (MinGW/LLVM)

```powershell
Set-Location C:\proj\schneier\LOKI97
gcc -O2 -o loki97_cli loki97.c loki97_cli.c
```

#### Microsoft Visual C++ (Developer Command Prompt)

```bat
cl /O2 /Fe:loki97_cli.exe loki97.c loki97_cli.c
```

### Сборка (Unix-подобные системы)

```sh
make loki97_cli
```

### Использование

```text
loki97_cli -mode ecb|cbc|cfb1 -enc|-dec -key HEX [-iv HEX] [-in FILE] [-out FILE] [--nopad]

Опции:
-mode     ecb | cbc | cfb1
-enc|-dec шифрование или расшифрование
-key      32/48/64 hex-символа — ключ 128/192/256 бит
-iv       32 hex-символа (128 бит). Обязателен для CBC и CFB1; опционален для ECB
-in       входной файл (по умолчанию — stdin)
-out      выходной файл (по умолчанию — stdout)
--nopad   отключить PKCS#7 padding для ECB/CBC
```

### Важные замечания

- **Ключи:**
  - 32 hex-символа → 128 бит
  - 48 hex-символов → 192 бит
  - 64 hex-символа → 256 бит
- **IV:** 32 hex-символа (128 бит). Обязателен для CBC и CFB1. В ECB при отсутствии используется нулевой IV.
- **Padding (ECB/CBC):**
  - Шифрование: PKCS#7 включён по умолчанию. Отключить с помощью `--nopad`.
  - Расшифрование: PKCS#7 удаляется по умолчанию. Используйте `--nopad` только если данные выровнены по блоку и без padding.
- **CFB1:** поразрядный режим; CLI интерпретирует длину ввода в байтах и передаёт шифру `байты*8` бит.

### Примеры (PowerShell)

Шифрование и расшифрование файла в режиме CBC с PKCS#7:

```powershell
$key = '00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF'
$iv  = '00000000000000000000000000000000'
.\loki97_cli -mode cbc -enc -key $key -iv $iv -in plain.bin -out cipher.bin
.\loki97_cli -mode cbc -dec -key $key -iv $iv -in cipher.bin -out plain2.bin
```

ECB без padding (длина ввода кратна 16):

```powershell
.\loki97_cli -mode ecb -enc -key 00112233445566778899AABBCCDDEEFF -in in.bin -out out.bin --nopad
```

### Быстрый самопроверка (CBC, PowerShell)

```powershell
Set-Location C:\proj\schneier\LOKI97
$b = New-Object byte[] 1024; (New-Object System.Random).NextBytes($b); [IO.File]::WriteAllBytes('plain.bin', $b)
$key='00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF'
$iv='00000000000000000000000000000000'
.\loki97_cli -mode cbc -enc -key $key -iv $iv -in plain.bin -out cipher.bin
.\loki97_cli -mode cbc -dec -key $key -iv $iv -in cipher.bin -out plain2.bin
$orig=[IO.File]::ReadAllBytes('plain.bin'); $back=[IO.File]::ReadAllBytes('plain2.bin')
($orig.Length -eq $back.Length) -and (@(0..($orig.Length-1)|%{ $orig[$_] -ne $back[$_] })|?{$_}).Count -eq 0
```

### Цели Makefile (Unix-подобные)

- `make loki97_cli` — собрать CLI
- `make` — собрать все программы (`aestest`, `aestime`, `test_ecb`, `test_cbc`, `test_cfb1`)

### Благодарности

LOKI97 — Lawrie Brown, Josef Pieprzyk и Jennifer Seberry (1997). Оригинальный эталонный код © 1998 Lawrie Brown & ITRACE (UNSW). CLI-обёртка добавлена для удобства работы в Windows.
