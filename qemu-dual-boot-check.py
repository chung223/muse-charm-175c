#!/usr/bin/env python3
"""在晶片模擬器（QEMU）上驗雙系統的切換。不碰板子、不碰序列埠。

第一部分：用「真正要裝到板子上」的兩份程式，看開機程式選哪一格、那一格的程式起不起得來。
  A 全新的板子（開機紀錄是空的）            → 應該進第一格（Muse）
  B 開機紀錄指向第二格                      → 應該進第二格（OpenAI，用 ESP-IDF 5.5.6 編的，由 6.0.3 的開機程式啟動）
  C 第二格的紀錄已作廢（切過去之後再重開機） → 應該回第一格（Muse）
  正式版 Muse 在模擬器裡跑不到主程式：模擬器的「四線快速讀取」會把資料錯開 2 個位元組，Muse 讀自己的簽章
  讀到錯的內容就中止（官方 tools/qemu_wg1200_boot.py 的說明寫的是同一個現象）。所以 A、C 只看到「選對格子、
  程式開始執行、停在那個檢查」為止；B 的 OpenAI 沒有那個檢查，會一路跑到主程式。

第二部分：第一格換成「模擬器專用版」Muse（qemu-dual-boot-build.sh 編的：同一份程式，只把讀取模式換成模擬器會的），
開機程式與第二格的 OpenAI 仍是真正要裝的那兩個檔。把整條路真的跑一遍：
  1 Muse 開機，執行設定頁「切換到 OpenAI」背後的那個函式 muse_dual_boot_switch()
    （模擬器沒有觸控螢幕，所以是用除錯器在主程式入口直接轉去執行它；函式本身、它驗簽章與寫紀錄的程式都是原樣）
  2 重開機 → 應該進 OpenAI，紀錄由開機程式改成「待確認」
  3 再重開機 → 應該回 Muse，紀錄改成「作廢」；接著再切一次
  4、5 再來一輪，確認可以反覆切
  6 對照組：第二格放「沒簽章」的 OpenAI → Muse 應該拒絕切換、紀錄不動

開機程式改寫開機紀錄的那幾次（全新板子的第一筆、「新的」→「待確認」、「待確認」→「作廢」）：晶片內建的寫入程式
在模擬器裡會卡死，所以由除錯器攔下開機程式要寫的內容，由這支腳本原樣寫進映像檔（見 Sim.boot 的說明）。
要寫什麼、寫在哪，都是開機程式自己算的。

模擬器驗不到的：螢幕、觸控、聲音、Wi-Fi、藍牙（模擬器沒有這塊板子的周邊），以及正式版的讀取模式與
「程式搬到外加記憶體執行」這兩項設定本身、晶片內建寫入程式本身。
模擬器的儲存晶片最大 16 MB（板子 32 MB），所以開機程式的檔頭與劃分表換成 16 MB 版；兩格程式的內容與位置不變。

用法：先 source IDF 6.0.3 的 export.sh，再 python qemu-dual-boot-check.py [輸出資料夾]
"""
import binascii, os, re, shutil, signal, struct, subprocess, sys, time
from pathlib import Path

ROOT = Path('/Volumes/Dev/muse')
ESP32 = ROOT / 'muse-gadget-sdk/esp32'
MUSE = ESP32 / 'build-muse-waveshare-s3-175c-charm'
MUSE_QEMU = ESP32 / 'build-muse-waveshare-s3-175c-charm-qemu'
OPENAI = ROOT / 'openai-live-work/build-175c/live_waveshare_round.signed.bin'
OPENAI_UNSIGNED = OPENAI.with_name('live_waveshare_round.bin')
OPENAI_ELF = OPENAI.with_name('live_waveshare_round.elf')
FLASH_SIZE = 16 * 1024 * 1024
OTADATA, SECTOR = 0x1D000, 0x1000
SLOT0, SLOT1 = 0x20000, 0x7E0000
STATES = {0: '新的', 1: '待確認', 2: '有效', 3: '無效', 4: '作廢', 0xFFFFFFFF: '未標記'}
BLANK = b'\xff' * SECTOR


def compose(out: Path, build: Path, slot1: Path, app_build: Path = None) -> bytearray:
    app_build = app_build or build      # 開機程式一律用 build 的；第一格的程式可以另外指定
    flash = bytearray(b'\xff' * FLASH_SIZE)
    # 開機程式的檔頭寫著 32 MB，模擬器的晶片只有 16 MB：用 esptool 只改檔頭那一格，程式本身不動。
    boot16 = out / 'bootloader-16mb.bin'
    subprocess.run([sys.executable, '-m', 'esptool', '--chip', 'esp32s3', 'merge-bin', '--flash-size', '16MB',
                    '-o', str(boot16), '0x0', str(build / 'bootloader/bootloader.bin')], check=True, capture_output=True)
    head = boot16.read_bytes()[:(build / 'bootloader/bootloader.bin').stat().st_size]
    flash[0:len(head)] = head
    # 劃分表：16 MB 之後的資料區（小程式、檔案、佇列）開機用不到，拿掉；前面每一區的位置與大小照舊。
    csv = [l for l in (ESP32 / 'partitions_muse_32mb.csv').read_text().splitlines()
           if l.strip() and not l.lstrip().startswith('#')]
    kept = [l for l in csv if int(l.split(',')[3].strip(), 0) < FLASH_SIZE]
    assert [l.split(',')[0].strip() for l in kept][:5] == ['nvs', 'otadata', 'phy_init', 'ota_0', 'ota_1'], kept
    csv16, table16 = out / 'partitions-16mb.csv', out / 'partitions-16mb.bin'
    csv16.write_text('\n'.join(kept) + '\n')
    subprocess.run([sys.executable, str(Path(os.environ['IDF_PATH']) / 'components/partition_table/gen_esp32part.py'),
                    '--flash-size', '16MB', str(csv16), str(table16)], check=True, capture_output=True)
    table = table16.read_bytes()
    flash[0x10000:0x10000 + len(table)] = table
    for offset, path in ((SLOT0, app_build / 'muse-gadget.bin'), (SLOT1, slot1)):
        data = path.read_bytes()
        assert len(data) <= 0x7C0000, path
        flash[offset:offset + len(data)] = data
    print(f'  開機程式 {(build / "bootloader/bootloader.bin").relative_to(ROOT)}')
    print(f'  第一格 {(app_build / "muse-gadget.bin").relative_to(ROOT)}（{(app_build / "muse-gadget.bin").stat().st_size:,} bytes）')
    print(f'  第二格 {slot1.relative_to(ROOT)}（{slot1.stat().st_size:,} bytes）')
    return flash


def entry(seq: int, state: int) -> bytes:
    crc = binascii.crc32(struct.pack('<I', seq), 0xFFFFFFFF) & 0xFFFFFFFF
    return struct.pack('<I20sII', seq, b'\xff' * 20, state, crc).ljust(SECTOR, b'\xff')


def otadata_of(flash: bytes) -> bytes:
    return bytes(flash[OTADATA:OTADATA + 2 * SECTOR])


def show(flash: bytes) -> str:
    out = []
    for i in (0, 1):
        seq, _, state, crc = struct.unpack_from('<I20sII', flash, OTADATA + i * SECTOR)
        if seq == 0xFFFFFFFF:
            out.append('空')
            continue
        good = crc == binascii.crc32(struct.pack('<I', seq), 0xFFFFFFFF) & 0xFFFFFFFF
        out.append(f'序號 {seq}（第 {(seq - 1) % 2 + 1} 格）{STATES.get(state, hex(state))}' + ('' if good else ' 檢查碼錯'))
    return ' ｜ '.join(out)


def clean(line: str) -> str:
    return re.sub(r'\x1b\[[0-9;]*m', '', line).rstrip()


class Sim:
    def __init__(self, out: Path):
        tools = Path(os.environ.get('IDF_TOOLS_PATH', '')) / 'tools/qemu-xtensa'
        found = sorted(tools.glob('*/qemu/bin/qemu-system-xtensa'))
        self.qemu = shutil.which('qemu-system-xtensa') or (str(found[-1]) if found else None)
        self.gdb = shutil.which('xtensa-esp32s3-elf-gdb')
        if not self.qemu or not self.gdb:
            sys.exit('找不到 qemu-system-xtensa 或 xtensa-esp32s3-elf-gdb（先 source IDF 的 export.sh）')
        self.out = out
        self.flash = out / 'flash.bin'
        self.efuse = out / 'efuse.bin'
        efuse = bytearray(1024); efuse[38] = 0x0C     # 晶片版本 0.3，跟官方的 QEMU 測試一樣
        self.efuse.write_bytes(efuse)
        self.port = 47200
        self.bl_write = None

    def use_bootloader(self, build: Path) -> None:
        nm = subprocess.run(['xtensa-esp32s3-elf-nm', str(build / 'bootloader/bootloader.elf')],
                            check=True, capture_output=True, text=True).stdout
        self.bl_write = int(re.search(r'^([0-9a-f]+) T bootloader_flash_write$', nm, re.M).group(1), 16)

    def boot(self, name: str, elf: Path, cmds: list, seconds: float, until: str = None):
        """One power-on, repeated while the bootloader's own otadata writes are being carried into the image.

        晶片內建的寫入程式在這個模擬器裡會卡死（擦除可以、寫入不行），所以開機程式每次要寫開機紀錄時，
        由除錯器攔下來、把它要寫的 32 個位元組原封不動存下，再由這支腳本寫進映像檔：
          - 寫的是「待確認」：開機程式接著就要啟動那一格，所以略過寫入讓它繼續跑，這次開機結束後再補寫。
          - 寫的是其他（全新板子的第一筆、或「作廢」）：先停下來補寫，再從頭開一次機；
            這時開機程式讀到的就是寫好之後的樣子，跟真機寫完繼續往下走的結果一樣。
        Returns (uart text, gdb text) of the last power-on."""
        self.bl_states = []          # 這次開機（含補寫後重開）開機程式寫過的狀態
        for attempt in range(3):
            text, gout = self.boot_once(f'{name}-{attempt}' if attempt else name, elf, cmds, seconds, until)
            writes = re.findall(r'BLWRITE n=(\d+) dest=(0x[0-9a-f]+) size=(\d+) seq=(\d+) state=(\d+) file=(\S+)', gout)
            flash = bytearray(self.flash.read_bytes())
            for n, dest, size, seq, state, path in writes:
                dest, data = int(dest, 16), Path(path).read_bytes()
                assert dest in (OTADATA, OTADATA + SECTOR) and len(data) == 32 == int(size), (dest, size)
                # 開機程式寫之前先擦了整格（擦除在模擬器裡是真的做了），這裡只補上它要寫的內容
                assert flash[dest:dest + SECTOR] == BLANK, '那一格應該已經被開機程式擦掉了'
                flash[dest:dest + 32] = data
                self.bl_states.append(int(state))
                print(f'     [開機程式寫紀錄] 第 {(dest - OTADATA) // SECTOR + 1} 筆 ← 序號 {seq}、{STATES.get(int(state), state)}')
            if writes:
                self.flash.write_bytes(flash)
            if 'BLWRITE-STOP' not in gout:
                return text, gout
            print('     （補寫後從頭再開一次機）')
        raise RuntimeError('開機程式連續三次都要改寫紀錄')

    def boot_once(self, name: str, elf: Path, cmds: list, seconds: float, until: str = None):
        """One power-on under gdb. Ends when gdb finishes its commands, when the UART log matches `until`,
        or after `seconds`. Returns (uart text, gdb text)."""
        self.port += 1
        log, gout = self.out / f'{name}.uart.log', self.out / f'{name}.gdb.txt'
        for f in (log, gout):
            if f.exists():
                f.unlink()
        qemu = subprocess.Popen(
            [self.qemu, '-M', 'esp32s3', '-m', '8M', '-S', '-gdb', f'tcp:127.0.0.1:{self.port}',
             '-drive', f'file={self.flash},if=mtd,format=raw',
             '-drive', f'file={self.efuse},if=none,format=raw,id=efuse',
             '-global', 'driver=nvram.esp32s3.efuse,property=drive,value=efuse',
             '-global', 'driver=timer.esp32s3.timg,property=wdt_disable,value=true',
             '-global', 'driver=ssi_psram,property=is_octal,value=true',
             '-display', 'none', '-monitor', 'none',
             '-chardev', f'file,id=uart0,path={log}', '-serial', 'chardev:uart0'],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(2)
        script = self.out / f'{name}.gdb'
        # 斷在開機程式 bootloader_flash_write 的第一道指令：這時參數還在呼叫端的 a10..a13、返回位址在 a8（call8）。
        script.write_text('\n'.join([
            'set pagination off', 'set confirm off', f'target remote 127.0.0.1:{self.port}', 'set $n = 0',
            f'hbreak *{self.bl_write:#x}', 'commands', 'silent', 'set $n = $n + 1',
            f'eval "dump binary memory {self.out}/{name}.blwrite-%d.bin $a11 $a11+$a12", $n',
            f'printf "BLWRITE n=%d dest=0x%x size=%d seq=%u state=%u file={self.out}/{name}.blwrite-%d.bin\\n", '
            '$n, $a10, $a12, *(unsigned int*)$a11, *(unsigned int*)($a11+24), $n',
            'if *(unsigned int*)($a11+24) == 1',
            '  set $a10 = 0', '  set $pc = ($a8 & 0x3fffffff) | 0x40000000', '  continue',
            'else', '  printf "BLWRITE-STOP\\n"', '  quit', 'end', 'end'] + cmds) + '\n')
        args = [self.gdb, '-batch', '-x', str(script)]
        with open(gout, 'wb') as f:
            gdb = subprocess.Popen(args + [str(elf)], stdout=f, stderr=subprocess.STDOUT)
            deadline = time.monotonic() + seconds
            try:
                while gdb.poll() is None and time.monotonic() < deadline:
                    time.sleep(0.5)
                    if until and log.exists() and re.search(until, log.read_text(errors='replace')):
                        time.sleep(1)
                        break
                if gdb.poll() is None:
                    gdb.send_signal(signal.SIGINT)    # 還在跑：打斷，讓後面的指令印出停在哪
                    try:
                        gdb.wait(timeout=10)
                    except subprocess.TimeoutExpired:
                        gdb.kill(); gdb.wait()
            finally:
                qemu.kill(); qemu.wait()              # 只結束自己開的這一個模擬器
        return (log.read_text(errors='replace') if log.exists() else ''), gout.read_text(errors='replace')


def uart_lines(text: str, pattern: str, limit: int = 14) -> None:
    shown = 0
    for line in map(clean, text.splitlines()):
        if re.search(pattern, line):
            print('    ', line[:170])
            shown += 1
            if shown >= limit:
                print('     …（後面是模擬器反覆重開，省略）')
                return


def loaded_offset(text: str):
    m = re.search(r'Loaded app from partition at offset (0x[0-9a-fA-F]+)', text)
    return int(m.group(1), 16) if m else None


def hit(gout: str, func: str) -> bool:
    return bool(re.search(r'hit Breakpoint \d+, (?:0x[0-9a-f]+ in )?' + re.escape(func) + r'\b', gout))


BOOT_LINES = r'2nd stage bootloader|trying OTA|Loaded app from partition|Project name|ESP-IDF:|secure_boot|abort\(\)|muse_dual_boot|Guru'


def part1(sim: Sim) -> list:
    print('\n━━ 第一部分：正式要裝的兩份程式')
    sim.use_bootloader(MUSE)
    base = compose(sim.out, MUSE, OPENAI)
    results = []
    for key, name, otadata, want, elf in (
            ('A', '全新板子（紀錄是空的）→ Muse', BLANK + BLANK, SLOT0, MUSE / 'muse-gadget.elf'),
            ('B', '紀錄指向第二格 → OpenAI', entry(2, 2) + BLANK, SLOT1, OPENAI_ELF),
            ('C', '第二格的紀錄已作廢 → 回 Muse', entry(2, 4) + BLANK, SLOT0, MUSE / 'muse-gadget.elf')):
        flash = bytearray(base)
        flash[OTADATA:OTADATA + 2 * SECTOR] = otadata
        sim.flash.write_bytes(flash)
        print(f'\n== {key} {name}\n   開機紀錄：{show(flash)}')
        text, gout = sim.boot(f'p1-{key}', elf, ['hbreak app_main', 'continue', 'bt 2'], 60,
                              until=r'abort\(\) was called')
        uart_lines(text, BOOT_LINES, 9)
        got = loaded_offset(text)
        project = re.search(r'Project name:\s+(\S+)', text)
        main = hit(gout, 'app_main')
        known_stop = 'Error reading metadata from running app' in text
        ok = got == want and (main or (elf.name == 'muse-gadget.elf' and project and known_stop))
        how = '跑到主程式' if main else ('程式開始執行，停在模擬器讀不對簽章的那個檢查（已知限制）' if known_stop else '沒跑到主程式')
        print(f'   → 選了 {hex(got) if got else "？"}（預期 {hex(want)}）{"✓" if got == want else "✗"}；{how}')
        results.append((f'{key} {name}', ok, how))
    return results


def part2(sim: Sim) -> list:
    print('\n━━ 第二部分：模擬器專用版 Muse ＋ 正式的 OpenAI，整條路實跑')
    muse_elf = MUSE_QEMU / 'muse-gadget.elf'
    if not muse_elf.exists():
        print('  沒有模擬器專用版（先跑 qemu-dual-boot-build.sh），跳過')
        return [('第二部分', False, '沒有模擬器專用版')]
    results = []
    # 在主程式入口（第一道指令）直接轉去執行切換函式：等同主程式一開始就呼叫它，然後返回。
    switch = ['hbreak *app_main', 'continue', 'bt 1', 'set $pc = muse_dual_boot_switch', 'delete',
              'hbreak muse_input_request_restart', 'continue', 'bt 3']
    plain = ['hbreak app_main', 'continue', 'bt 2']

    def step(n, title, elf, cmds, want_offset, seconds, until=None):
        before = sim.flash.read_bytes()
        print(f'\n== {n} {title}\n   開機前紀錄：{show(before)}')
        text, gout = sim.boot(f'p2-{n}', elf, cmds, seconds, until)
        uart_lines(text, BOOT_LINES)
        after = sim.flash.read_bytes()
        print(f'   開機後紀錄：{show(after)}')
        got = loaded_offset(text)
        print(f'   → 選了 {hex(got) if got else "？"}（預期 {hex(want_offset)}）{"✓" if got == want_offset else "✗"}')
        return text, gout, before, after, got == want_offset

    def state(flash, i):
        seq, _, st, _ = struct.unpack_from('<I20sII', flash, OTADATA + i * SECTOR)
        return seq, st

    def newest(flash):
        es = [state(flash, i) for i in (0, 1)]
        es = [e for e in es if e[0] != 0xFFFFFFFF]
        return max(es) if es else None

    def entries(flash):
        return [e for e in (state(flash, i) for i in (0, 1)) if e[0] != 0xFFFFFFFF]

    def do_switch(n, title):
        text, gout, before, after, picked = step(n, title, muse_elf, switch, SLOT0, 600)
        started, done = hit(gout, 'app_main'), hit(gout, 'muse_input_request_restart')
        new = newest(after)
        wrote = new is not None and (new[0] - 1) % 2 == 1 and new[1] == 0
        print(f'   → Muse 自己跑到主程式 {"✓" if started else "✗"}；驗過第二格的簽章、寫下切換紀錄並要求重開機 '
              f'{"✓" if done and wrote else "✗"}')
        return picked and started and done and wrote, before, after

    def to_openai(n):
        text, gout, before, after, picked = step(n, '重開機 → 應該進 OpenAI', OPENAI_ELF, plain, SLOT1, 120)
        main, new = hit(gout, 'app_main'), newest(after)
        pending = new is not None and new[1] == 1
        print(f'   → OpenAI 跑到主程式 {"✓" if main else "✗"}；紀錄由開機程式改成「待確認」 {"✓" if pending else "✗"}')
        results.append((f'{n} 進 OpenAI', picked and main and pending, show(after)))

    # 開機程式用正式版那一份（要裝到板子上的同一個檔），只有第一格換成模擬器專用版 Muse。
    sim.use_bootloader(MUSE)
    sim.flash.write_bytes(compose(sim.out, MUSE, OPENAI, app_build=MUSE_QEMU))
    ok, before, after = do_switch(1, 'Muse 開機，執行「切換到 OpenAI」')
    results.append(('1 Muse 驗簽章、寫切換紀錄', ok, show(after)))
    to_openai(2)
    ok, before, after = do_switch(3, '再重開機 → 應該回 Muse；接著再切一次')
    aborted = 4 in sim.bl_states        # Muse 接著又切了一次，會把那一筆蓋成「新的」，所以看開機程式當時寫了什麼
    print(f'   → 開機程式先把上一筆改成「作廢」才回 Muse {"✓" if aborted else "✗"}')
    results.append(('3 自動回 Muse、再切一次', ok and aborted, show(after)))
    to_openai(4)
    text, gout, before, after, picked = step(5, '再重開機 → 應該回 Muse', muse_elf, plain, SLOT0, 120)
    started, new = hit(gout, 'app_main'), newest(after)
    aborted = new is not None and new[1] == 4
    print(f'   → 回到 Muse 並跑到主程式 {"✓" if started else "✗"}；紀錄變成「作廢」 {"✓" if aborted else "✗"}')
    results.append(('5 又回 Muse', picked and started and aborted, show(after)))

    # 對照組：第二格是沒簽章的 OpenAI，Muse 應該拒絕
    print()
    sim.flash.write_bytes(compose(sim.out, MUSE, OPENAI_UNSIGNED, app_build=MUSE_QEMU))
    text, gout, before, after, picked = step(6, '對照組：第二格沒簽章 → Muse 應該拒絕切換', muse_elf, switch, SLOT0, 600,
                                             until=r'muse_dual_boot: .* not started')
    refused = bool(re.search(r'muse_dual_boot: .* not started', text)) and not hit(gout, 'muse_input_request_restart')
    untouched = not any((seq - 1) % 2 == 1 for seq, _ in entries(after))
    print(f'   → Muse 拒絕 {"✓" if refused else "✗"}；沒有寫下指向第二格的紀錄 {"✓" if untouched else "✗"}')
    results.append(('6 沒簽章的被拒絕', picked and refused and untouched, show(after)))
    return results


def main() -> int:
    out = Path(sys.argv[1] if len(sys.argv) > 1 else '/tmp/qemu-dual-boot')
    out.mkdir(parents=True, exist_ok=True)
    sim = Sim(out)
    results = part1(sim) + part2(sim)
    print('\n━━ 結果')
    for name, ok, note in results:
        print(f'  {"✓" if ok else "✗"} {name}：{note}')
    return 0 if all(ok for _, ok, _ in results) else 1


if __name__ == '__main__':
    sys.exit(main())
