# TSCartoon

**Experimental renderer for The Simpsons: Hit & Run on TrimUI Brick Pro (StockOS, AArch64).** This unofficial mod requires a compatible native port that you already own. The release contains the renderer, a PC installer and launch scripts. No game executable, art, music, video, translations, save files or device credentials are included.

## Cài đặt trên máy tính

1. Tải ZIP **TSCartoon-v0.1.0-alpha.1.zip** trong Releases. Kiểm tra SHA-256 và giải nén trên máy tính. Dùng Python 3.11 trở lên.
2. Chuẩn bị một bản sao sạch của thư mục port gốc trên máy tính. Dùng bản Brick Pro StockOS có `runtime/hitandrun`, `runtime.sha256`, `.bpk-owner`, `game/assets.sha256`, hai trình bảo vệ và dữ liệu đầy đủ. Bản PC thông thường không dùng trực tiếp được.
3. Mở terminal tại thư mục vừa giải nén chứa `install.py`. Chạy lệnh sau với hai đường dẫn riêng. Thư mục đầu ra phải chưa tồn tại.

```powershell
py -3.11 install.py "D:\Ports\SimpsonsHitRun" "D:\Ports\TSCartoon"
```

4. Sau khi kiểm tra xong, chép nguyên thư mục **TSCartoon** mới vào `/mnt/SDCARD/Ports/`. Giữ nguyên tệp ẩn và quyền chạy. Không giải nén trên thẻ. Nếu tab Ports chưa làm mới, mở rồi đóng một mục khác.
5. Chọn **TSCartoon**. Giữ **Start + Select** để thoát. Bản mới lưu riêng trong `userdata`. Muốn quay lại thì mở port gốc. Trước khi gỡ bản mod, sao lưu `userdata`.

Bản công khai dùng ngôn ngữ và phim của port đầu vào. Phần Việt hóa, phụ đề, họa tiết xử lý từ dữ liệu game và bảng màu riêng trên máy thử nghiệm không nằm trong ZIP. Màu sắc và một số bề mặt sẽ khác. Chỉ chia sẻ ZIP mod. Thư mục sau cài đặt chứa game của bạn.

## Install and rollback

Check the release checksum. Extract the mod ZIP on a computer. With Python 3.11+, run `python install.py /path/to/SimpsonsHitRun /path/to/TSCartoon` from the extracted mod directory. The input must be a clean native Brick Pro port. Reserve about 2.2 GB of free space for the new directory. The installer verifies the engine, runtime dependencies and 3,751 game files and creates a separate port without copying saves. Copy the prepared output to the StockOS Ports folder. Keep hidden files and executable permissions. Launch TSCartoon and hold Start + Select to exit. Switch back to the original port at any time. Back up the new userdata directory before removing it.

| Compatibility | SHA-256 |
| --- | --- |
| Native game | `8c69df751684909f24184c0d285b3248e727ce453e1a01792bf25516300449c2` |
| Game manifest | `6f888b4631decb0e7442771f859a57eb8da36c22e2db11de2b54dad672f32f55` |

The installer accepts the two runtime manifests listed in `package/install.py`. Do not bypass the checks. The speed effect depends on this exact engine build. The PC installer accepts the original executable name. After installation, folder and launcher names may use ASCII letters, digits, underscores and hyphens. Keep the launcher's .sh extension. Update `config.json` when changing the launcher or icon. The label is independent. Keep internal data and library names. To verify installed core files without starting gameplay, run `sh launch.sh --verify-only` from the port folder on the Brick.

## Scope and test status

- Cel shading, black outlines, procedural character colour table, mild peripheral blur at speed and a native HUD. Adaptive scene resolution stays within 768×576 to 1024×768. Target 30 FPS.
- A per-program bit mask skips unchanged shader parameters. Application writes invalidate dependent entries. Array writes and unchecked slots retain the fallback path. Normal play omits per-frame CSV recording and benchmark control-file polling.
- The renderer adjusts affinity only for its own process. The launcher keeps the original scope guard and exit chord. No firmware changes.
- **Alpha · PACKAGING_NOT_BOOT_VERIFIED.** A synthetic 60,000-draw test matched the previous renderer's ordered uniform updates. A loader probe resolved all three SDL hooks on a Brick Pro. These checks cannot certify FPS, save/load, audio or a full playthrough of this public package. A prior private build crashed while driving. The cause remains unknown. Keep backups.

## Build from source

Use Zig 0.13.0, Python 3.11+ and NumPy (tested with 2.3.5). Set `ZIG` if Zig is outside PATH. Set `GLES_INCLUDE` to a Khronos headers directory containing GLES2/gl2.h and KHR/khrplatform.h. Run the following from the repository root in a fresh checkout.

```sh
python build.py
python test.py
python pack.py
```

The generated ZIP and digest go in `dist/`. The colour volume is calculated by `palette.py`. Material identifiers and GLSL strings live in `src/` and `tables/`. The default build has no private texture banks. The test uses a synthetic driver to compare the optimized and full uniform walks. Its timings are host-side only. The optional `tests/loader.c` probe checks the actual shared object behind the SDL hooks using dlsym and dladdr.

## License

MIT covers the original mod code. The game, trademarks and third-party runtime components remain with their respective owners. No affiliation with the game publisher or hardware manufacturer. Keep the assembled game folder private.
