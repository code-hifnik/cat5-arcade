# Put CAT5 ARCADE back on the M5

Everything that is needed after the M5 was wiped or used for something else: the program and the
saved games of 2026-12-08, 20:31. Nothing has to be built.

**По-русски:** чтобы вернуть всё после стирания M5, подключи его по USB, открой PowerShell в папке
проекта и выполни шаги 1 и 2. Вернутся все игры и все сейвы. Перед тем как стирать M5, сделай
свежую копию сейвов (раздел "Save again before wiping").

## Restore

1. Once per PC: install Python (python.org), then the flash tool:

   ```powershell
   python -m pip install esptool pyserial
   ```

2. Plug in the M5, close everything that uses its port, and run this in the project folder.
   **It overwrites the program and the saves that are on the M5.**

   ```powershell
   python -m esptool --chip esp32 --port COM5 write_flash 0x1000 restore/bootloader.bin 0x8000 restore/partitions.bin 0x9000 restore/nvs.bin 0xe000 restore/boot_app0.bin 0x10000 restore/firmware.bin 0x310000 restore/littlefs.bin
   ```

The M5 restarts by itself into the menu. Another port than COM5? `python -m serial.tools.list_ports -v`
shows them; the M5 is the one with CH9102. If it stops half way, lay the M5 down and run it again.

## Save again before wiping

The saves here are from one moment. If you played after it, copy them again first. The M5 restarts
and its screen is black for about two minutes. Go back to the menu first (hold SELECT + START).

```powershell
python -m esptool --chip esp32 --port COM5 read_flash 0x9000 0x5000 backups/nvs_new.bin
```

```powershell
python -m esptool --chip esp32 --port COM5 read_flash 0x310000 0xE0000 restore/littlefs.bin
```

```powershell
python tools/nvs_clean.py backups/nvs_new.bin restore/nvs.bin
```

(Make the folder `backups` first if it is not there.) Then commit and push `restore/`.

## What is what

| File | Address | What |
| --- | --- | --- |
| `bootloader.bin`, `partitions.bin`, `boot_app0.bin` | 0x1000, 0x8000, 0xE000 | start-up code and the map of the memory |
| `firmware.bin` | 0x10000 | all games (normal build, no WiFi data or Claude key in it) |
| `nvs.bin` | 0x9000 | progress, stars, best scores, CAT5 level, settings |
| `littlefs.bin` | 0x310000 | Junk Jalopy vehicles, Cat-Airlines planes, the log |
| `older/` | 0x9000 (`nvs_*`), 0x310000 (`fs_*`) | saves from before bigger changes; use an `nvs_` and an `fs_` with the same name (`nvs_backup_2026-12-02.bin` has no `fs_`) |

- The `nvs` files are copies **without the WiFi name and password** that UIFlow (the program that was on
  the M5 before) had stored there. The arcade does not use them. UIFlow will ask for the WiFi again.
- Never commit an `nvs` file straight from the M5: run `tools/nvs_clean.py` first.
- Only the program of the arcade is in here, not UIFlow. M5Burner puts UIFlow back.
