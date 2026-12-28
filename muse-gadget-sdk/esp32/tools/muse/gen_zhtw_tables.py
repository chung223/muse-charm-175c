#!/usr/bin/env python3
"""產生 muse_lang.c 的繁體中文（台灣）翻譯表。

以葡文表（目前最完整的一份）的英文鍵為準，逐條對應中文；
缺任何一條就報錯，確保鍵與原始碼一字不差。
用法：python3 zhtw_tables.py <muse_lang.c 路徑>   → 把 C 區塊印到 stdout
"""
import re
import sys
from pathlib import Path

# 鍵是 C 字串字面值的「原樣內容」（\n、%% 都照原始碼寫法），值是中文。
STATUS = {
    r"Waking up": "啟動中",
    r"READY": "待命中",
    r"Ready": "待命中",
    r"Error": "發生錯誤",
    r"Goodbye": "再見",
    r"Wi-Fi off": "Wi-Fi 已關閉",
    r"Set up Wi-Fi": "請設定 Wi-Fi",
    r"No Wi-Fi": "沒有 Wi-Fi",
    r"Reconnecting": "重新連線中",
    r"Connecting": "連線中",
    r"Can't reach Muse": "連不上 Muse",
    # 最上面那排圖示旁的小字是 8 px 的英數字型，中文放不進去（會壓到下面的
    # 狀態字），所以比照小螢幕的寫法只留符號與數字。
    r"USB power": "USB",
    r"Charging %d%%": "+%d%%",
    r"Battery %d%%": "%d%%",
}

MESSAGES = {
    # 語音
    r"Waking up...": "啟動中...",
    r"LISTENING...": "聆聽中...",
    r"Recording...": "錄音中...",
    r"LISTENING %.1fs": "聆聽中 %.1fs",
    r"Recording %.1fs": "錄音中 %.1fs",
    r"Sending voice note": "正在送出語音",
    r"Note sent, waiting for Muse": "已送出，等 Muse 回覆",
    r"Hold to talk": "按住久一點再說話",
    r"Record a longer note": "請說久一點",
    r"Microphone error, try again": "麥克風出錯，請再試一次",
    r"SET UP MUSE FIRST": "請先設定 Muse",
    r"Set up Muse first": "請先設定 Muse",
    r"Not now": "先不要",
    r"No Wi-Fi": "沒有 Wi-Fi",
    r"Audio didn't start": "聲音沒有啟動",
    r"Muse has an answer": "Muse 有回覆了",
    r"No reply yet": "還沒有回覆",
    r"One moment...": "請稍候...",
    r"Input lost, press again": "沒收到，請再按一次",
    r"Mic buffer full, release and retry": "錄太久了，放開再試一次",
    r"Reply missed, hold to try again": "漏掉回覆，按住再問一次",
    # 稍後再送的語音
    r"Couldn't save the note": "語音存不起來",
    r"Saved, will try again": "已存下，稍後再試",
    r"Saved, sends when online": "已存下，連上網就送出",
    r"Sending saved note": "正在送出存下的語音",
    r"Saved note sent": "存下的語音已送出",
    r"COULDN'T SEND A SAVED NOTE": "存下的語音送不出去",
    r"Saved note: will try again": "存下的語音：稍後再試",
    r"Notes still waiting to send": "還有語音等著送出",
    r"MAY HAVE SENT - SEE MUSE APP": "可能已送出，請看 Muse App",
    # 失敗的一輪
    r"CAN'T REACH MUSE": "連不上 Muse",
    r"Can't reach Muse": "連不上 Muse",
    r"MUSE NOT SET UP": "還沒設定 Muse",
    r"LOST CONNECTION TO MUSE": "跟 Muse 的連線斷了",
    r"NO REPLY FROM MUSE": "Muse 沒有回覆",
    r"DIDN'T CATCH THAT": "沒聽清楚，請再說一次",
    r"Didn't catch that": "沒聽清楚，請再說一次",
    r"Missed that. Say it again.": "沒聽清楚，請再說一次",
    r"MUSE STOPPED LISTENING": "Muse 停止聆聽了",
    r"MUSE COULDN'T LISTEN": "Muse 沒辦法聆聽",
    r"MUSE DIDN'T TAKE IT": "Muse 沒有收到",
    r"INTERRUPTED": "已中斷",
    r"CANCELLED": "已取消",
    r"SETTINGS CHANGED": "設定已變更",
    r"REPLY TOO LONG": "回覆太長",
    r"REPLY TOO LONG: SEE MUSE APP": "回覆太長，請看 Muse App",
    r"REPLY BUFFER LIMIT - TRY AGAIN": "回覆放不下，請再試一次",
    r"MUSE REPLY ACCESS DENIED (403)": "Muse 拒絕存取 (403)",
    r"MUSE REPLY AUTH REQUIRED (401)": "Muse 要求重新登入 (401)",
    r"CAN'T SUBSCRIBE TO MUSE": "收不到 Muse 的訊息",
    r"CAN'T KEEP UP": "處理不過來",
    r"OUT OF MEMORY": "記憶體不足",
    # 即時通話
    r"Connecting to Muse...": "正在接通 Muse...",
    r"Hanging up...": "掛斷中...",
    r"Hold yellow to talk": "按住黃鍵說話",
    r"In a call, press to hang up": "通話中，按一下掛斷",
    # 按鍵與電源
    r"Speaker on": "喇叭已開",
    r"Speaker off": "喇叭已關",
    r"Hold to mute": "按住可靜音",
    r"Hold to unmute": "按住可取消靜音",
    r"Hold to power off": "按住可關機",
    r"Goodbye!": "再見！",
    r"Couldn't power off": "關機失敗",
    r"Phone setup on": "手機設定已開啟",
    r"Phone setup: %s": "手機設定：%s",
    r"Phone setup off": "手機設定已關閉",
    r"Resetting...": "重設中...",
    r"RESTARTING...": "重新啟動中...",
}

MENU = {
    # 列
    r"Volume": "音量",
    r"Speaker": "喇叭",
    r"Brightness": "亮度",
    r"Mic gain": "麥克風音量",
    r"Auto-sleep": "自動休眠",
    r"Text size": "文字大小",
    r"Phone setup": "手機設定",
    r"Status": "狀態",
    r"Battery": "電池",
    r"Reset pairing": "重設配對",
    r"Screen off": "關閉螢幕",
    r"Power off": "關機",
    r"Close menu": "關閉選單",
    # 說話鍵的作用
    r"Change": "變更",
    r"Toggle": "切換",
    r"Open": "開啟",
    r"Select": "選擇",
    r"Close": "關閉",
    r"Back": "返回",
    r"Reset": "重設",
    r"Cancel": "取消",
    r"Esc Back": "Esc 返回",
    r"Esc Cancel": "Esc 取消",
    r" Down": " 往下",
    r"Down ": "往下 ",
    # 值
    r"On": "開",
    r"Off": "關",
    r"Not set": "未設定",
    r"Joining": "加入中",
    r"Failed": "失敗",
    r"Not found": "找不到",
    r"Never": "永不",
    r"30 s": "30 秒",
    r"1 min": "1 分",
    r"2 min": "2 分",
    r"5 min": "5 分",
    r"10 min": "10 分",
    r"Small": "小",
    r"Medium": "中",
    r"Large": "大",
    r"Extra small": "特小",
    r"Extra large": "特大",
    r"Custom": "自訂",
    # 標題
    r"MENU": "選單",
    r"MENU  ^v Move  <> Change": "選單  ^v 移動  <> 變更",
    # 整頁（欄位對齊：中文字佔兩格）
    r"Wi-Fi %s\nIP    %s\nLink  %s\nMuse  %s\nPhone %s\nPower %s\nVer   %s":
        r"Wi-Fi %s\nIP    %s\n連線  %s\nMuse  %s\n手機  %s\n電源  %s\n版本  %s",
    r"off": "關",
    r"offline": "離線",
    r"Connected": "已連線",
    r"Starting": "啟動中",
    r"Ready to pair": "可以配對了",
    r"App connected": "App 已連上",
    r"Confirm pairing": "請確認配對",
    r"Connecting": "連線中",
    r"Online": "已上線",
    r"Offline": "離線",
    r"Error": "錯誤",
    r"Not set up": "尚未設定",
    r"Saved": "已儲存",
    r"Can't connect": "連不上",
    r"Unplug USB to\nmeasure how\nlong the\nbattery lasts.": r"拔掉 USB\n就會開始\n測量電池\n能用多久。",
    r"%s %s\nBatt  %d>%d%%\nRate  %s\nFull  %s\nOff   %s\nSleep %s\nWakes %s\nBusy  %s":
        r"%s %s\n電量  %d>%d%%\n耗電  %s\n滿電  %s\n關機  %s\n睡眠  %s\n喚醒  %s\n忙碌  %s",
    r"On batt": "用電池",
    r"Last run": "上一次",
    r"Turn Muse off?\n\nPress the %s button to turn it back on.": r"要關機嗎？\n\n按 %s 鍵可以再開機。",
    r"Forget Wi-Fi and the Muse app pairing, then restart?": "要清除 Wi-Fi 與 Muse App 的配對，然後重新啟動嗎？",
    # 配對卡
    r"Pairing code": "配對碼",
    r"Enter on phone": "在手機上輸入",
    r"Enter it on your phone": "請在手機上輸入",
    r"Press": "請按",
    r"Press button": "請按按鍵",
    r"%s button": "%s 鍵",
    r"Press the %s button": "請按 %s 鍵",
    r"Muse app": "Muse App",
    r"Pair with Muse": "與 Muse App 配對",
    r"Confirm": "確認",
    r"Tap Confirm to pair": "點「確認」完成配對",
    # 最新回覆頁
    r"LATEST REPLY": "最新回覆",
    r"No reply yet": "還沒有回覆",
    r"New reply": "有新回覆",
    r"Latest reply unavailable": "讀不到最新回覆",
    # 觸控設定頁
    r"Settings": "設定",
    r"Run apps": "執行小程式",
    r"Apps": "小程式",
    r"Muse": "Muse",
    r"Bluetooth": "藍牙",
    r"Screen": "螢幕",
    r"Sound": "聲音",
    r"Sleep": "休眠",
    r"Phone camera": "手機相機",
    r"Not nearby": "不在附近",
    r"Mic only": "只有麥克風",
    r"No audio": "沒有聲音",
    r"Muted": "已靜音",
    r"Ready": "已就緒",
    r"No phone": "沒有手機",
    r"30 seconds": "30 秒",
    r"1 minute": "1 分鐘",
    r"2 minutes": "2 分鐘",
    r"5 minutes": "5 分鐘",
    r"Show": "顯示",
    r"Hide": "隱藏",
    r"Password": "密碼",
    r"Empty if it's open": "沒有密碼就留空",
    r"Other network": "其他網路",
    r"Network name": "網路名稱",
    r"Saved networks": "已儲存的網路",
    r"Tap to forget": "點一下可移除",
    r"Hidden": "隱藏的網路",
    r"saved": "已儲存",
    r"secured": "有密碼",
    r"open": "無密碼",
    r"saved  ": "已儲存  ",
    r"open  ": "無密碼  ",
    r"No networks found": "找不到網路",
    r"WI-FI": "WI-FI",
    r"  Scan for networks": "  搜尋網路",
    r"Other network...": "其他網路...",
    r"MAC address": "MAC 位址",
    r"Muse remembers up to 8 networks and joins the strongest one in range. Tap a saved one twice to forget it.":
        "最多可記住 8 個網路，會自動連上訊號最強的那個。對已儲存的網路點兩下可以移除。",
    r"Wi-Fi is off": "Wi-Fi 已關閉",
    r"No saved networks. Scan and pick one.": "還沒有儲存的網路，請搜尋後選一個。",
    r"Joining %s\n%s": r"正在加入 %s\n%s",
    r"Connected to %s\n%s": r"已連上 %s\n%s",
    r"Connected to %s\n%s  -  %d dBm": r"已連上 %s\n%s  -  %d dBm",
    r"No saved network nearby\nLooking again within a minute": r"附近沒有已儲存的網路\n一分鐘內會再找一次",
    r"Couldn't join %s\n%s": r"無法加入 %s\n%s",
    r"Scanning...": "搜尋中...",
    r"PROXY": "代理伺服器",
    r"Configure Proxy": "設定代理伺服器",
    r"Port": "連接埠",
    r"Username": "使用者名稱",
    r"Save": "儲存",
    r"Proxy server": "代理伺服器",
    r"Host name or IP": "主機名稱或 IP",
    r"Proxy port": "代理連接埠",
    r"Proxy username": "代理使用者名稱",
    r"Proxy password": "代理密碼",
    r"Invalid; select mode": "格式不對，請選擇模式",
    r"Check server, port and authentication": "請檢查伺服器、連接埠與帳號密碼",
    r"Saving...": "儲存中...",
    r"Save failed; try again": "儲存失敗，請再試一次",
    r"Busy or network forgotten; try again": "忙碌中或網路已移除，請再試一次",
    r"Cloud connections use this network's proxy. Local traffic stays direct.":
        "連到雲端時會走這個網路的代理伺服器，區域網路內的連線維持直連。",
    r"SDK token": "SDK 通行碼",
    r"Empty keeps the current one; a new one restarts": "留空就沿用目前的；填新的會重新啟動",
    r"Muse server": "Muse 伺服器",
    r"Empty for the default": "留空使用預設值",
    r"VM ID": "VM ID",
    r"Optional": "可不填",
    r"Device token": "裝置通行碼",
    r"Empty keeps the current one": "留空就沿用目前的",
    r"Resetting...": "重設中...",
    r"Tap again to reset": "再點一次確定重設",
    r"MUSE": "MUSE",
    r"Server": "伺服器",
    r"Test connection": "測試連線",
    r"not paired": "尚未配對",
    r"paired": "已配對",
    r"paired with another SDK token, pair again to use this one": "配對時用的是另一組 SDK 通行碼，要用這組請重新配對",
    r"Muse app: %s\n%s": r"Muse App：%s\n%s",
    r"Set here": "在這裡設定的",
    r"Set": "已設定",
    r"Not a token": "不是通行碼",
    r"Not allowed": "不允許",
    r"Not saved": "沒有儲存",
    r"Forget paired phones": "移除已配對的手機",
    r"Visible as %s": "顯示名稱：%s",
    r"Phone connected\n%s": r"手機已連上\n%s",
    r"Paired": "已配對",
    r"Waiting for pairing": "等待配對",
    r"Voice notes": "語音訊息",
    r"Off: hold yellow to talk live, release to listen; blue ends the call. On: hold yellow to send a voice note. Applies to the next call.":
        "關：按住黃鍵即時說話，放開聽回覆，藍鍵掛斷。開：按住黃鍵送出語音訊息。下一次通話起生效。",
    r"Mic level": "麥克風音量",
    r"Talk at arm's length: the bar should reach green (-30 to -15 dBFS) without going orange.":
        "隔一隻手臂的距離說話：音量條到綠色（-30 到 -15 dBFS）、不變成橘色最剛好。",
    r"  Sleep now": "  立刻休眠",
    r"Screen timeout on battery": "用電池時多久關螢幕",
    r"On USB the screen stays on, charging or charged. Tap the screen, press a button or plug in USB to wake.":
        "接著 USB 時螢幕會一直亮著。點螢幕、按按鍵或接上 USB 都能喚醒。",
    r"Used": "已使用",
    r"A full charge": "充滿一次",
    r"Chip asleep": "晶片睡眠",
    r"Wakes": "喚醒次數",
    r"CPU busy": "CPU 忙碌",
    r"  Start over": "  重新測量",
    r"Measures from unplugging USB until it's plugged back in. The gauge moves in 1% steps, so give it a few hours. Chip asleep is time in light sleep; CPU busy is time a core was running a task.":
        "從拔掉 USB 量到再接上為止。電量一次只跳 1%，請放幾個小時再看。「晶片睡眠」是淺睡的時間；「CPU 忙碌」是處理器在工作的時間。",
    r"%d h %d min": "%d 小時 %d 分",
    r"%d min": "%d 分",
    r"No battery": "沒有電池",
    r"Unplug USB to start measuring.": "拔掉 USB 就會開始測量。",
    r"On battery for %s": "已用電池 %s",
    r"Last run: %s on battery": "上一次：用電池 %s",
    r"None": "無",
    r"lasts ~%d h": "約可用 %d 小時",
    r"measuring": "測量中",
    r"%d%% so far": "目前用了 %d%%",
    r"Also kept awake by: %s": "另外讓它醒著的還有：%s",
    r"  Power off": "  關機",
    r"Restart": "重新啟動",
}

# 葡文表沒有的頁面（顯示、錶面、外觀、頭像、聊天、說話方式、密碼鎖、關於、
# 開發人員、手機設定）。鍵以「…」結尾的是開頭比對：原始碼裡那句是好幾段
# 相鄰字串接起來的，產生器會找出完整的那一句。
MENU_EXTRA = [
    # 設定首頁
    (r"Live call", "即時通話"),
    (r"Watch face", "錶面"),
    (r"Display", "顯示"),
    (r"Appearance", "外觀"),
    (r"Avatar", "頭像"),
    (r"Passcode", "密碼鎖"),
    (r"Talk", "說話方式"),
    (r"Chat", "聊天"),
    (r"About", "關於"),
    (r"Developer", "開發人員"),
    (r"Side", "副對話"),
    (r"Main", "主對話"),
    (r"Both", "都可以"),
    (r"Button", "按鍵"),
    (r"Start", "開始"),
    (r"End", "掛斷"),
    (r"Tap again", "再點一次"),
    (r"Unplug first", "請先拔 USB"),
    (r"Not connected", "未連線"),
    # 顯示
    (r"Orientation", "方向"),
    (r"Upright", "直立"),
    (r"Auto", "自動"),
    (r"Set upright", "設為直立"),
    (r"Use Auto and hold upright", "請選自動並拿直"),
    (r"Upright saved", "已記住直立方向"),
    (r"In Auto, hold the screen upright for one second, then tap Set upright.",
     "選「自動」後把螢幕拿直一秒，再點「設為直立」。"),
    (r"Screen timeout", "多久關螢幕"),
    (r"10 seconds", "10 秒"),
    (r"Sleep when charged", "充飽後休眠"),
    (r"Always", "一律"),
    (r"Never keeps a lit screen on from when the charger reports full until USB is unplugged.",
     "選「永不」：充飽後螢幕會一直亮到拔掉 USB。"),
    (r"On USB the screen times out as on battery. Tap the screen, press a button or plug in USB to wake.",
     "接著 USB 時螢幕也會照設定的時間關閉。點螢幕、按按鍵或接上 USB 都能喚醒。"),
    (r"Rotation", "旋轉"),
    (r"Lift to wake", "抬起喚醒"),
    (r"Face-down quiet", "蓋著靜音"),
    (r"Lift to wake: lift and tilt…",
     "抬起喚醒：拿起來把螢幕轉向自己。蓋著靜音：螢幕朝下時停止播放，翻回來才繼續。動作控制比較耗電，關機後不能用動作喚醒。"),
    # 錶面、外觀、頭像
    (r"Pixel Muse", "像素 Muse"),
    (r"My Muse", "我的 Muse"),
    (r"Size", "大小"),
    (r"Automatic", "自動"),
    (r"Dark", "深色"),
    (r"Light", "淺色"),
    (r"APPEARANCE", "外觀"),
    (r"Theme", "主題"),
    (r"Could not save appearance", "外觀儲存失敗"),
    (r"Automatic follows the content background when available.", "「自動」會盡量跟著內容的背景色。"),
    (r"AVATAR", "頭像"),
    (r"Source", "來源"),
    (r"Built-in", "內建"),
    (r"Local Pixel Pack", "本機像素包"),
    (r"Refresh now", "立刻更新"),
    (r"Clear saved avatar", "清除已存的頭像"),
    (r"Could not save avatar source", "頭像來源儲存失敗"),
    (r"No matching pixel pack", "沒有對應的像素包"),
    # 聊天、說話方式
    (r"Main chat", "主對話"),
    (r"Side chat", "副對話"),
    (r"New side chat", "開新的副對話"),
    (r"Where your voice notes go. A side chat…",
     "選擇語音訊息要送到哪裡。送到副對話就不會混進 Muse App 的主對話；「開新的副對話」會另開一個。"),
    (r"Screen and button", "螢幕和按鍵"),
    (r"Screen only", "只用螢幕"),
    (r"Button only", "只用按鍵"),
    (r"Hold Muse on the screen, or the %s button, to talk.", "按住螢幕上的 Muse，或按住 %s 鍵就能說話。"),
    (r"Vibrate to talk", "開始聆聽時震動"),
    (r"A short buzz when Muse starts listening.", "Muse 開始聆聽時短震一下。"),
    (r"Wake word", "喚醒詞"),
    # 密碼鎖
    (r"Turn passcode on", "開啟密碼鎖"),
    (r"Lock", "上鎖時機"),
    (r"After 5 min", "5 分鐘後"),
    (r"Change passcode", "變更密碼"),
    (r"Change code", "變更密碼"),
    # 關於、開發人員
    (r"Model", "型號"),
    (r"FW", "韌體"),
    (r"Last reset", "上次重啟原因"),
    (r"Power on", "開機"),
    (r"Crash", "當機"),
    (r"Watchdog", "卡住後自動重啟"),
    (r"Wake from sleep", "從睡眠喚醒"),
    (r"Low voltage", "電壓不足"),
    (r"Other", "其他"),
    (r"Muse Gadgets. Developer mode is on.", "Muse Gadgets，開發人員模式已開啟。"),
    (r"Muse Gadgets. Tap FW five times for developer mode.", "Muse Gadgets。連點「韌體」五下可開啟開發人員模式。"),
    (r"Developer mode on", "開發人員模式已開啟"),
    (r"Developer mode", "開發人員模式"),
    (r"Free memory", "可用記憶體"),
    (r"Up", "已開機"),
    (r"Tests", "測試"),
    (r"Tap again to restart", "再點一次重新啟動"),
    (r"Restarting...", "重新啟動中..."),
    # 雙系統（CONFIG_MUSE_DUAL_BOOT）：設定頁最下面那一列
    (r"Switch to OpenAI", "切換到 OpenAI"),
    (r"Switching...", "切換中..."),
    (r"Not installed", "還沒安裝"),
    (r"Couldn't switch", "切換失敗"),
    (r"Ask Muse for an image", "請 Muse 畫一張圖"),
    (r"No tests on this board.", "這塊板子沒有測試項目。"),
    # Wi-Fi 與用手機設定
    (r"Set up with phone", "用手機設定"),
    (r"Pauses Muse for up to 3 minutes.", "設定期間 Muse 會暫停，最多 3 分鐘。"),
    (r"Turn on Wi-Fi first.", "請先開啟 Wi-Fi。"),
    (r"Starting phone setup...", "正在啟動手機設定..."),
    (r"Looking for nearby networks...", "正在搜尋附近的網路..."),
    (r"Checking the connection...", "正在確認連線..."),
    (r"Connected and saved.\nYour phone can leave setup.", r"已連線並儲存。\n手機可以離開設定頁了。"),
    (r"Could not connect. Check the network name and password, then try again.", "連不上。請檢查網路名稱和密碼後再試一次。"),
    (r"Setup timed out. Go back and start again for a new code.", "設定逾時。請返回重新開始，取得新的代碼。"),
    (r"Setup cancelled.", "已取消設定。"),
    (r"Turn on Wi-Fi and finish any calls or scans before trying again.", "請先開啟 Wi-Fi，並等通話或搜尋結束後再試。"),
    (r"Could not save the network.", "網路儲存失敗。"),
    (r"Could not start setup. Go back and try again.", "無法開始設定。請返回再試一次。"),
    (r"No page? Open http://192.168.4.1\nBack to cancel", r"沒跳出頁面？請開 http://192.168.4.1\n返回即可取消"),
    (r"Join this Wi-Fi network?", "要加入這個 Wi-Fi 網路嗎？"),
    (r"Password supplied", "已提供密碼"),
    (r"No password", "沒有密碼"),
    (r"Join network", "加入網路"),
    (r"Back to cancel", "返回即可取消"),
    (r"Confirm within", "請在時間內確認"),
    (r"Join with your phone", "用手機加入"),
    (r"Manual: HTTP CONNECT", "手動：HTTP CONNECT"),
    (r"Manual: SOCKS5", "手動：SOCKS5"),
    # Muse 與藍牙頁的說明
    (r"Pair with the Muse app to use your account; a device token here overrides it…",
     "用 Muse App 配對就會使用你的帳號；在這裡填裝置通行碼會蓋過它，通行碼很長，用藍牙傳比較方便。VM ID 用來指定你的其中一台 VM。SDK 通行碼從 gadgets.muse.ai 取得，在這裡填的會取代韌體內建的；畫面只顯示它的長度與 SHA-256 的開頭，不會顯示內容。重設配對在藍牙頁。"),
    (r"When on, Muse is visible to phones nearby.…",
     "開啟後，附近的手機找得到這台裝置。可以在 Muse App 設定 Wi-Fi 與帳號，或用 Chrome 開 tools/muse/ble_setup.html，連線後輸入裝置顯示的代碼來配對。設定完成後，每次開啟的 10 分鐘內可以變更 Wi-Fi 與帳號。"),
]

ZH = {"STATUS": STATUS, "MESSAGES": MESSAGES, "MENU": MENU}

# 一筆：{ [LV_SYMBOL_X ]"英文"[ LV_SYMBOL_Y], [LV_SYMBOL_X ]"譯文"[ LV_SYMBOL_Y] }
ENTRY = re.compile(
    r'\{ ((?:LV_SYMBOL_\w+ )?)"((?:[^"\\]|\\.)*)"((?: LV_SYMBOL_\w+)?),\s*'
    r'(?:LV_SYMBOL_\w+ )?"(?:[^"\\]|\\.)*"(?: LV_SYMBOL_\w+)? \}'
)


def code_literals(muse_dir: Path) -> set[str]:
    """components/muse 裡（muse_lang.c 以外）所有字串字面值；相鄰的幾段也接成一句。"""
    found = set()
    for path in sorted(muse_dir.glob("*.c*")):
        if path.name == "muse_lang.c":
            continue
        code = path.read_text(encoding="utf-8")
        found.update(re.findall(r'"((?:[^"\\\n]|\\.)*)"', code))
        joined = re.sub(r'"[ \t]*\\?\n[ \t]*"', "", code)
        found.update(re.findall(r'"((?:[^"\\\n]|\\.)*)"', joined))
    return found


def main() -> None:
    lang_c = Path(sys.argv[1])
    src = lang_c.read_text(encoding="utf-8")
    start = src.index("#elif CONFIG_MUSE_UI_LANG_PT_BR\n")
    end = src.index("#elif CONFIG_MUSE_UI_LANG_ZH_TW\n") if "#elif CONFIG_MUSE_UI_LANG_ZH_TW\n" in src \
        else src.index("#endif /* language tables */")
    pt = src[start:end]
    out = ["#elif CONFIG_MUSE_UI_LANG_ZH_TW",
           "/* Traditional Chinese (Taiwan). The English keys are the Portuguese",
           " * table's, in its order, then the settings pages that table lacks.",
           " * Hanzi come from the caption font (Noto Sans TC 16 px,",
           " * CONFIG_MUSE_CJK_FONT_NOTO_TC); beside Montserrat 20, the menu and",
           " * settings pages' size, from fonts/muse_font_zhtw_20.c first. On the",
           " * pages with lined-up columns a hanzi is two cells wide. The power label",
           " * beside the top row's icons stays ASCII, as a small screen's: it is unscii 8,",
           " * and 16 px hanzi there would run into the state under it. */"]
    literals = code_literals(lang_c.parent)
    problems, used = [], {k: set() for k in ZH}
    for name, body in re.findall(r"static const muse_lang_entry_t (\w+)\[\] = \{(.*?)\n\};", pt, re.S):
        out.append(f"static const muse_lang_entry_t {name}[] = {{")
        for pre, en, post in ENTRY.findall(body):
            if en not in ZH[name]:
                problems.append(f"缺翻譯 {name}: {en!r}")
                continue
            used[name].add(en)
            out.append(f'    {{ {pre}"{en}"{post}, {pre}"{ZH[name][en]}"{post} }},')
        if name == "MENU":
            out.append("    /* Pages the Portuguese table doesn't have. */")
            seen = set(used[name])
            for key, zh in MENU_EXTRA:
                if key.endswith("…"):
                    # 接起來的整句最長；單獨那一段只是它的開頭
                    hits = sorted((l for l in literals if l.startswith(key[:-1])), key=len)
                    if not hits or not all(hits[-1].startswith(h) for h in hits):
                        problems.append(f"開頭比對找不到唯一的一句（{len(hits)} 句）：{key!r}")
                        continue
                    key = hits[-1]
                if key not in literals:
                    problems.append(f"原始碼沒有這句：{key!r}")
                elif key in seen:
                    problems.append(f"重複：{key!r}")
                seen.add(key)
                out.append(f'    {{ "{key}", "{zh}" }},')
        out.append("};")
        out.append("")
    for n in ZH:
        problems += [f"多出來（葡文表沒有這個鍵）{n}: {k!r}" for k in ZH[n] if k not in used[n]]
    if problems:
        print("\n".join(problems), file=sys.stderr)
        sys.exit(1)
    print("\n".join(out).rstrip("\n"))


if __name__ == "__main__":
    main()
