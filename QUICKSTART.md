# Быстрый старт — LOKI97 CLI

## 1. Сборка

**Windows (GCC/Clang):**
```powershell
gcc -O2 -o loki97_cli loki97.c loki97_cli.c
```

**Windows (Visual C++):**
```bat
cl /O2 /Fe:loki97_cli.exe loki97.c loki97_cli.c
```

**Linux/macOS:**
```sh
make loki97_cli
```

## 2. Шифрование файла (CBC)

```powershell
.\loki97_cli -mode cbc -enc -key 00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF -iv 00000000000000000000000000000000 -in plain.bin -out cipher.bin
```

## 3. Расшифрование файла (CBC)

```powershell
.\loki97_cli -mode cbc -dec -key 00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF -iv 00000000000000000000000000000000 -in cipher.bin -out plain2.bin
```

## 4. Параметры

| Опция  | Описание                                    |
|--------|---------------------------------------------|
| `-mode`| `ecb`, `cbc` или `cfb1`                     |
| `-enc` | шифрование                                  |
| `-dec` | расшифрование                               |
| `-key` | ключ в hex: 32 симв. (128 бит), 48 (192), 64 (256) |
| `-iv`  | вектор инициализации: 32 hex-символа (обязателен для CBC/CFB1) |
| `-in`  | входной файл                                |
| `-out` | выходной файл                               |
| `--nopad` | без PKCS#7 padding (для ECB/CBC при выровненной длине) |

## 5. Проверка

Создайте тестовый файл и зашифруйте/расшифруйте:

```powershell
$b = New-Object byte[] 1024
(New-Object System.Random).NextBytes($b)
[IO.File]::WriteAllBytes('plain.bin', $b)

.\loki97_cli -mode cbc -enc -key 00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF -iv 00000000000000000000000000000000 -in plain.bin -out cipher.bin
.\loki97_cli -mode cbc -dec -key 00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF -iv 00000000000000000000000000000000 -in cipher.bin -out plain2.bin

# Сравнение
$orig = [IO.File]::ReadAllBytes('plain.bin')
$back = [IO.File]::ReadAllBytes('plain2.bin')
($orig.Length -eq $back.Length) -and -not (Compare-Object $orig $back)
```

Если вывод `True` — всё работает.

Подробности в [README.md](README.md).
