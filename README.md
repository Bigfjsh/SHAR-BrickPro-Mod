# TSCartoon

**Experimental renderer for The Simpsons: Hit & Run on TrimUI Brick Pro (StockOS, AArch64).** This unofficial mod requires a compatible native port that you already own. The release contains the renderer, a PC installer and launch scripts. No game executable, art, music, video, translations, save files or device credentials are included.
## ❤️ Support the Project

If you enjoy playing the game, consider buying me a coffee

| 🇻🇳 Bank Transfer | 🌎 PayPal | ☕ Gank |
| :---: | :---: | :---: |
| <img src="assets/donate/bank.png" width="150"> | <img src="assets/donate/paypal.png" width="150"> | <img src="assets/donate/gank.png" width="150"> |

## v0.1.0-alpha.2

Bản thử nghiệm này cập nhật trình khởi chạy. Game đọc trước một số tệp giao diện lúc mở. Trong khi chơi, trình khởi chạy kiểm tra ngưỡng pin và RAM bằng lệnh có sẵn của shell. Chỉ các dòng báo lỗi được giữ trong RAM. Chưa xác nhận hết hiện tượng kẹt ở màn bản quyền.

## Cài đặt trên máy tính

1. Tải ZIP **TSCartoon-v0.1.0-alpha.2.zip** trong Releases. Kiểm tra SHA-256 và giải nén trên máy tính. Dùng Python 3.11 trở lên.
2. Chuẩn bị một bản sao sạch của thư mục port gốc trên máy tính. Dùng bản Brick Pro StockOS có `runtime/hitandrun`, `runtime.sha256`, `.bpk-owner`, `game/assets.sha256`, hai trình bảo vệ và dữ liệu đầy đủ. Bản PC thông thường không dùng trực tiếp được.
3. Mở terminal tại thư mục vừa giải nén chứa `install.py`. Chạy lệnh sau với hai đường dẫn riêng. Thư mục đầu ra phải chưa tồn tại.

```powershell
py -3.11 install.py "D:\Ports\SimpsonsHitRun" "D:\Ports\TSCartoon"
```

4. Sau khi kiểm tra xong, chép nguyên thư mục **TSCartoon** mới vào `/mnt/SDCARD/Ports/`. Giữ nguyên tệp ẩn và quyền chạy. Không giải nén trên thẻ. Nếu tab Ports chưa làm mới, mở rồi đóng một mục khác.
5. Chọn **TSCartoon**. Lưu trong game trước khi thoát. Giữ **Start + Select** rồi chờ về Ports trước khi tắt máy. Các ô lưu dạng `Save1` đến `Save8` được chép từ RAM vào `userdata/files` khi thoát bình thường. Tắt nguồn đột ngột có thể làm mất tiến độ phiên này.
6. Khi nâng cấp, sao lưu cả thư mục bản cũ. Dựng bản mới từ port gốc ở một thư mục khác. Muốn giữ tiến độ, chép thư mục `userdata` đã sao lưu sang bản mới khi game đã thoát. Giữ bản cũ cho đến khi kiểm tra được mục chơi tiếp. Muốn quay lại, mở port gốc hoặc khôi phục thư mục đã sao lưu.

Nếu gặp lỗi, kiểm tra `/tmp/tscartoon-errors.log` trên máy trước khi mở lại hoặc tắt nguồn. Khi đồng bộ ô lưu thất bại, tìm đường dẫn thư mục tạm trong log và sao lưu các tệp `game/Save*` tại đó ngay. Bản cập nhật không thể khôi phục dữ liệu RAM đã mất ở những phiên trước.

Bản công khai dùng ngôn ngữ và phim của port đầu vào. Phần Việt hóa, phụ đề, họa tiết xử lý từ dữ liệu game và bảng màu riêng trên máy thử nghiệm không nằm trong ZIP. Màu sắc và một số bề mặt sẽ khác. Chỉ chia sẻ ZIP mod. Thư mục sau cài đặt chứa game của bạn.

## Install and rollback

Check the release checksum. Extract the mod ZIP on a computer. With Python 3.11+, run `python install.py /path/to/SimpsonsHitRun /path/to/TSCartoon` from the extracted mod directory. The input must be a clean native Brick Pro port. Reserve about 2.2 GB of free space for the new directory. The installer verifies the engine, runtime dependencies and 3,751 game files and creates a separate port without copying saves. Copy the prepared output to the StockOS Ports folder. Keep hidden files and executable permissions. Save in the game, hold Start + Select and wait for Ports before powering off. Numeric save slots are staged in RAM and copied to `userdata/files` on normal exit. A power loss can discard the current session.

For upgrades, back up your old installation and build the new port in a separate directory. Copy your backed-up `userdata` into the new installation while the game is closed. Keep the previous folder until you have checked Continue. Switch back by opening the original port or restoring the previous folder. Install the complete release as a unit so the launcher and its checksums match.

## Launcher changes in alpha.2

- Preload a few startup UI files once. Intermittent stalls on the copyright screen are still under investigation.
- Check the safety thresholds every two seconds using shell builtins. Retain the exit shortcut, the 80 MiB minimum available memory during play, and the 8% low-battery cutoff when unplugged.
- Filter runtime errors into `/tmp/tscartoon-errors.log` in RAM, capped at 64 KiB. The next launch replaces the log. A normal Start + Select exit no longer looks like a failed hotkey watcher.
- On a failed slot copy or abnormal game exit, the launcher retains the temporary folder for recovery. Check the log and copy the affected `game/Save*` files out of that folder before rebooting. Previously lost saves cannot be restored by upgrading.

| Compatibility | SHA-256 |
| --- | --- |
| Native game | `8c69df751684909f24184c0d285b3248e727ce453e1a01792bf25516300449c2` |
| Game manifest | `6f888b4631decb0e7442771f859a57eb8da36c22e2db11de2b54dad672f32f55` |

The installer accepts the two runtime manifests listed in `package/install.py`. Do not bypass the checks. The speed effect depends on this exact engine build. The PC installer accepts the original executable name. After installation, folder and launcher names may use ASCII letters, digits, underscores and hyphens. Keep the launcher's .sh extension. Update `config.json` when changing the launcher or icon. The label is independent. Keep internal data and library names. To verify installed core files without starting gameplay, run `sh launch.sh --verify-only` from the port folder on the Brick.

## Scope and test status

- Cel shading, black outlines, procedural character colour table, mild peripheral blur at speed and a native HUD. Adaptive scene resolution stays within 768×576 to 1024×768. Target 30 FPS.
- A per-program bit mask skips unchanged shader parameters. Application writes invalidate dependent entries. Array writes and unchecked slots retain the fallback path. Normal play omits per-frame CSV recording and benchmark control-file polling.
- The renderer adjusts affinity only for its own process. The launcher keeps the original scope guard and exit chord. No firmware changes.
- **Alpha · PACKAGING_NOT_BOOT_VERIFIED.** The launcher tests cover simulated save/restore, an empty save, safety thresholds and error filtering. Full-device validation of this public build is pending. A synthetic 60,000-draw test matched the previous renderer's ordered uniform updates. A loader probe resolved all three SDL hooks on a Brick Pro. These checks cannot certify FPS, save/load, audio or a full playthrough of this public package. A prior private build crashed while driving. The cause remains unknown. Keep backups.

## Build from source

Use Zig 0.13.0, Python 3.11+ and NumPy (tested with 2.3.5). Set `ZIG` if Zig is outside PATH. Set `GLES_INCLUDE` to a Khronos headers directory containing GLES2/gl2.h and KHR/khrplatform.h. Run the following from the repository root in a fresh checkout.

```sh
python build.py
python test.py
python tests/launcher.py
python pack.py
```

The launcher test requires a POSIX shell and standard utilities on PATH. Set `SH` to the shell executable if needed. The generated ZIP and digest go in `dist/`. The colour volume is calculated by `palette.py`. Material identifiers and GLSL strings live in `src/` and `tables/`. The default build has no private texture banks. The test uses a synthetic driver to compare the optimized and full uniform walks. Its timings are host-side only. The optional `tests/loader.c` probe checks the actual shared object behind the SDL hooks using dlsym and dladdr.

## License

MIT covers the original mod code. The game, trademarks and third-party runtime components remain with their respective owners. No affiliation with the game publisher or hardware manufacturer. Keep the assembled game folder private.
