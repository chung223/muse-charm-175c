/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "muse_lang.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "muse_text.h"
#include "sdkconfig.h"
#if !CONFIG_MUSE_UI_FREEINK
#include "lvgl.h"
#endif

/*
 * A translation is looked up by its English text, so a caption the code
 * changes falls back to English rather than to the wrong words.
 * test_muse_lang.py checks that each English text is still in the code, that
 * a translation keeps its format conversions and status names the English's
 * case, and that every letter is one its fonts have. A language adds its
 * tables, the Montserrat sizes its letters need and a Kconfig choice. The
 * touch boards' settings pages (muse_settings_ui.c) are translated in
 * Brazilian Portuguese only; their text goes through muse_lang_menu.
 */
typedef struct {
    const char *en, *text;
} muse_lang_entry_t;

#if CONFIG_MUSE_UI_LANG_VI || CONFIG_MUSE_UI_LANG_PT_BR || CONFIG_MUSE_UI_LANG_ZH_TW
#if CONFIG_MUSE_UI_LANG_VI
/* Short names, in sentence case like the English: they head the
 * screen. A turn's listening, thinking and speaking show no name.
 * READY: muse_ui.c sizes the state row with it. */
static const muse_lang_entry_t STATUS[] = {
    { "Waking up", "Đang khởi động" },
    { "READY", "SẴN SÀNG" },
    { "Ready", "Sẵn sàng" },
    { "Error", "Lỗi" },
    { "Goodbye", "Tạm biệt" },
    { "Wi-Fi off", "Wi-Fi đang tắt" },
    { "Set up Wi-Fi", "Chưa cài Wi-Fi" },
    { "No Wi-Fi", "Không có Wi-Fi" },
    { "Reconnecting", "Đang kết nối lại" },
    { "Connecting", "Đang kết nối" },
    { "Can't reach Muse", "Không kết nối được" },
    { "USB power", "Nguồn USB" },
    { "Charging %d%%", "Đang sạc %d%%" },
    { "Battery %d%%", "Pin %d%%" },
};

/* Sentence case: a capital with two marks (Ấ, Ễ) is cramped in 16 px. */
static const muse_lang_entry_t MESSAGES[] = {
    /* The voice path (muse_voice.c, muse_app.c) */
    { "Waking up...", "Đang khởi động..." },
    { "Recording...", "Đang ghi âm..." },
    { "Recording %.1fs", "Đang ghi âm %.1fs" },
    { "Sending voice note", "Đang gửi tin nhắn thoại" },
    { "Note sent, waiting for Muse", "Đã gửi, đang chờ Muse" },
    { "Hold to talk", "Giữ nút lâu hơn để nói" },   /* a press too short to count */
    { "Record a longer note", "Hãy ghi âm lâu hơn" },
    { "Microphone error, try again", "Lỗi mic - thử lại" },
    { "Set up Muse first", "Hãy cài đặt Muse trước" },
    { "Not now", "Để sau" },   /* a re-setup's prompt dismissed */
    { "No Wi-Fi", "Không có Wi-Fi" },
    { "Can't reach Muse", "Không kết nối được Muse" },
    { "Didn't catch that", "Chưa nghe rõ, nói lại nhé" },
    { "Missed that. Say it again.", "Chưa nghe rõ, nói lại nhé" },
    { "Audio didn't start", "Lỗi khởi động âm thanh" },
    /* Notes saved to send later */
    { "Couldn't save the note", "Không lưu được tin nhắn" },
    { "Saved, will try again", "Đã lưu, sẽ thử lại" },
    { "Saved, sends when online", "Đã lưu, sẽ gửi khi có mạng" },
    { "Sending saved note", "Đang gửi tin nhắn đã lưu" },
    { "Saved note sent", "Đã gửi tin nhắn đã lưu" },
    { "COULDN'T SEND A SAVED NOTE", "Không gửi được tin nhắn đã lưu" },
    { "Saved note: will try again", "Tin nhắn đã lưu: sẽ thử lại" },
    { "Notes still waiting to send", "Còn tin nhắn chờ gửi" },
    { "MAY HAVE SENT - SEE MUSE APP", "Có thể đã gửi: xem app Muse" },
    /* A turn that failed (Muse's own errors, muse_chat*.c) */
    { "CAN'T REACH MUSE", "Không kết nối được Muse" },
    { "MUSE NOT SET UP", "Chưa cài đặt Muse" },
    { "LOST CONNECTION TO MUSE", "Mất kết nối với Muse" },
    { "NO REPLY FROM MUSE", "Muse chưa trả lời" },
    { "DIDN'T CATCH THAT", "Chưa nghe rõ, nói lại nhé" },
    { "MUSE STOPPED LISTENING", "Muse đã ngừng nghe" },
    { "MUSE COULDN'T LISTEN", "Muse không nghe được" },
    { "MUSE DIDN'T TAKE IT", "Muse không nhận tin nhắn" },
    { "INTERRUPTED", "Đã bị ngắt" },
    { "CANCELLED", "Đã huỷ" },
    { "SETTINGS CHANGED", "Đã đổi cài đặt" },
    { "REPLY TOO LONG", "Câu trả lời quá dài" },
    { "REPLY TOO LONG: SEE MUSE APP", "Trả lời quá dài: xem app Muse" },
    { "REPLY BUFFER LIMIT - TRY AGAIN", "Bộ nhớ đệm đầy, thử lại nhé" },
    { "MUSE REPLY ACCESS DENIED (403)", "Muse từ chối truy cập (403)" },
    { "MUSE REPLY AUTH REQUIRED (401)", "Muse cần đăng nhập lại (401)" },
    { "CAN'T SUBSCRIBE TO MUSE", "Không nhận được tin từ Muse" },
    { "CAN'T KEEP UP", "Xử lý không kịp" },
    { "OUT OF MEMORY", "Hết bộ nhớ" },
    /* Buttons and power */
    { "Speaker on", "Đã bật loa" },
    { "Speaker off", "Đã tắt loa" },
    { "Hold to mute", "Giữ để tắt tiếng" },
    { "Hold to unmute", "Giữ để bật tiếng" },
    { "Hold to power off", "Giữ để tắt máy" },
    { "Goodbye!", "Tạm biệt!" },
    { "Couldn't power off", "Không tắt được máy" },
    { "Phone setup on", "Đã bật cài đặt qua điện thoại" },
    { "Phone setup: %s", "Cài qua ĐT: %s" },
    { "Phone setup off", "Đã tắt cài đặt qua điện thoại" },
    { "Resetting...", "Đang đặt lại..." },
    { "RESTARTING...", "Đang khởi động lại..." },
};

/* The button menu (muse_menu.c) and the pairing card (muse_ui.c): sentence
 * case, in Montserrat, but for the titles and pages, drawn in unscii, whose
 * accented letters come from the caption font. */
static const muse_lang_entry_t MENU[] = {
    /* Rows */
    { "Volume", "Âm lượng" },
    { "Speaker", "Loa" },
    { "Brightness", "Độ sáng" },
    { "Mic gain", "Độ nhạy mic" },
    { "Auto-sleep", "Tự ngủ" },
    { "Text size", "Cỡ chữ" },
    { "Phone setup", "Cài qua điện thoại" },
    { "Status", "Trạng thái" },
    { "Battery", "Pin" },
    { "Reset pairing", "Đặt lại ghép nối" },
    { "Screen off", "Tắt màn hình" },
    { "Power off", "Tắt máy" },
    { "Close menu", "Đóng menu" },
    /* What the talk button does */
    { "Change", "Đổi" },
    { "Toggle", "Bật/tắt" },
    { "Open", "Mở" },
    { "Select", "Chọn" },
    { "Close", "Đóng" },
    { "Back", "Quay lại" },
    { "Reset", "Đặt lại" },
    { "Cancel", "Huỷ" },
    { "Esc Back", "Esc Quay lại" },
    { "Esc Cancel", "Esc Huỷ" },
    { LV_SYMBOL_DOWN " Down", LV_SYMBOL_DOWN " Xuống" },
    { "Down " LV_SYMBOL_RIGHT, "Xuống " LV_SYMBOL_RIGHT },
    /* Values */
    { "On", "Bật" },
    { "Off", "Tắt" },
    { "Not set", "Chưa cài" },
    { "Joining", "Đang vào" },
    { "Failed", "Lỗi" },
    { "Not found", "Không thấy" },
    { "Never", "Không bao giờ" },
    { "30 s", "30 giây" },
    { "1 min", "1 phút" },
    { "2 min", "2 phút" },
    { "5 min", "5 phút" },
    { "10 min", "10 phút" },
    { "Small", "Nhỏ" },
    { "Medium", "Vừa" },
    { "Large", "Lớn" },
    { "Extra small", "Rất nhỏ" },
    { "Extra large", "Rất lớn" },
    { "Custom", "Tuỳ chỉnh" },
    /* Titles: the menu's, upper case; the others are their rows' names above */
    { "MENU", "CÀI ĐẶT" },
    { "MENU  ^v Move  <> Change", "CÀI ĐẶT  ^v Chọn  <> Đổi" },
    /* Pages, their columns lined up as in the English */
    { "Wi-Fi %s\nIP    %s\nLink  %s\nMuse  %s\nPhone %s\nPower %s\nVer   %s",
      "Wi-Fi %s\nIP    %s\nLink  %s\nMuse  %s\nĐT    %s\nNguồn %s\nBản   %s" },
    { "off", "tắt" },
    { "offline", "mất mạng" },
    { "Connected", "Đã kết nối" },
    { "Starting", "Đang khởi động" },
    { "Ready to pair", "Chờ ghép nối" },
    { "App connected", "App đã kết nối" },
    { "Confirm pairing", "Xác nhận ghép nối" },
    { "Connecting", "Đang kết nối" },
    { "Online", "Trực tuyến" },
    { "Offline", "Ngoại tuyến" },
    { "Error", "Lỗi" },
    { "Not set up", "Chưa cài" },
    { "Saved", "Đã lưu" },
    { "Can't connect", "Không kết nối được" },
    { "Unplug USB to\nmeasure how\nlong the\nbattery lasts.", "Rút USB để\nđo xem pin\ndùng được\nbao lâu." },
    { "%s %s\nBatt  %d>%d%%\nRate  %s\nFull  %s\nOff   %s\nSleep %s\nWakes %s\nBusy  %s",
      "%s %s\nPin   %d>%d%%\nHao   %s\nĐầy   %s\nTắt   %s\nNgủ   %s\nThức  %s\nBận   %s" },
    { "On batt", "Dùng pin" },
    { "Last run", "Lần trước" },
    { "Turn Muse off?\n\nPress the %s button to turn it back on.", "Tắt Muse?\n\nBấm nút %s để bật lại." },
    { "Forget Wi-Fi and the Muse app pairing, then restart?", "Quên Wi-Fi và ghép nối app Muse, rồi khởi động lại?" },
    /* The pairing card */
    { "Pairing code", "Mã ghép nối" },
    { "Enter on phone", "Nhập trên điện thoại" },
    { "Enter it on your phone", "Nhập mã trên điện thoại" },
    { "Press", "Bấm" },
    { "Press button", "Bấm nút" },
    { "%s button", "Nút %s" },
    { "Press the %s button", "Bấm nút %s" },
    { "Muse app", "App Muse" },
    { "Pair with Muse", "Ghép nối với Muse" },
    { "Confirm", "Xác nhận" },
    { "Tap Confirm to pair", "Chạm Xác nhận để ghép nối" },
};

#elif CONFIG_MUSE_UI_LANG_PT_BR
/* Short names, in sentence case like the English (READY: muse_ui.c sizes
 * the state row with it): they head the screen. No accents, so the unscii
 * status font draws them as it is. */
static const muse_lang_entry_t STATUS[] = {
    { "Waking up", "Iniciando" },
    { "READY", "PRONTO" },
    { "Ready", "Pronto" },
    { "Error", "Erro" },
    { "Goodbye", "Tchau" },
    { "Wi-Fi off", "Wi-Fi desligado" },
    { "Set up Wi-Fi", "Configure o Wi-Fi" },
    { "No Wi-Fi", "Sem Wi-Fi" },
    { "Reconnecting", "Reconectando" },
    { "Connecting", "Conectando" },
    { "Can't reach Muse", "Sem conexao" },
    { "USB power", "Energia USB" },
    { "Charging %d%%", "Carregando %d%%" },
    { "Battery %d%%", "Bateria %d%%" },
};

/* Upper case like the English; accented capitals come from the caption
 * font (CONFIG_MUSE_LATIN_FONT). */
static const muse_lang_entry_t MESSAGES[] = {
    /* The voice path */
    { "Waking up...", "INICIANDO..." },
    { "LISTENING...", "OUVINDO..." },
    { "Recording...", "GRAVANDO..." },
    { "LISTENING %.1fs", "OUVINDO %.1fs" },
    { "Recording %.1fs", "GRAVANDO %.1fs" },
    { "Sending voice note", "ENVIANDO ÁUDIO" },
    { "Note sent, waiting for Muse", "ENVIADO - AGUARDANDO O MUSE" },
    { "Hold to talk", "SEGURE MAIS PARA FALAR" },
    { "Record a longer note", "GRAVE UM ÁUDIO MAIS LONGO" },
    { "Microphone error, try again", "ERRO NO MICROFONE - TENTE DE NOVO" },
    { "SET UP MUSE FIRST", "CONFIGURE O MUSE PRIMEIRO" },
    { "Set up Muse first", "CONFIGURE O MUSE PRIMEIRO" },
    { "Not now", "AGORA NÃO" },
    { "No Wi-Fi", "SEM WI-FI" },
    { "Audio didn't start", "FALHA AO INICIAR O ÁUDIO" },
    { "Muse has an answer", "O MUSE TEM UMA RESPOSTA" },
    { "No reply yet", "AINDA SEM RESPOSTA" },
    { "One moment...", "UM MOMENTO..." },
    { "Input lost, press again", "ENTRADA PERDIDA - APERTE DE NOVO" },
    { "Mic buffer full, release and retry", "MIC CHEIO - SOLTE E TENTE DE NOVO" },
    { "Reply missed, hold to try again", "RESPOSTA PERDIDA - SEGURE E REPITA" },
    /* Notes saved to send later */
    { "Couldn't save the note", "NÃO DEU PARA SALVAR O ÁUDIO" },
    { "Saved, will try again", "SALVO, VOU TENTAR DE NOVO" },
    { "Saved, sends when online", "SALVO, ENVIA QUANDO TIVER REDE" },
    { "Sending saved note", "ENVIANDO ÁUDIO SALVO" },
    { "Saved note sent", "ÁUDIO SALVO ENVIADO" },
    { "COULDN'T SEND A SAVED NOTE", "NÃO DEU PARA ENVIAR O ÁUDIO SALVO" },
    { "Saved note: will try again", "ÁUDIO SALVO: VOU TENTAR DE NOVO" },
    { "Notes still waiting to send", "ÁUDIOS AINDA AGUARDANDO ENVIO" },
    { "MAY HAVE SENT - SEE MUSE APP", "PODE TER SIDO ENVIADO: VEJA NO APP" },
    /* A turn that failed */
    { "CAN'T REACH MUSE", "SEM CONEXÃO COM O MUSE" },
    { "Can't reach Muse", "SEM CONEXÃO COM O MUSE" },
    { "MUSE NOT SET UP", "MUSE NÃO CONFIGURADO" },
    { "LOST CONNECTION TO MUSE", "CONEXÃO COM O MUSE PERDIDA" },
    { "NO REPLY FROM MUSE", "O MUSE NÃO RESPONDEU" },
    { "DIDN'T CATCH THAT", "NÃO ENTENDI, FALE DE NOVO" },
    { "Didn't catch that", "NÃO ENTENDI, FALE DE NOVO" },
    { "Missed that. Say it again.", "NÃO ENTENDI, FALE DE NOVO" },
    { "MUSE STOPPED LISTENING", "O MUSE PAROU DE OUVIR" },
    { "MUSE COULDN'T LISTEN", "O MUSE NÃO CONSEGUIU OUVIR" },
    { "MUSE DIDN'T TAKE IT", "O MUSE NÃO RECEBEU" },
    { "INTERRUPTED", "INTERROMPIDO" },
    { "CANCELLED", "CANCELADO" },
    { "SETTINGS CHANGED", "CONFIGURAÇÕES ALTERADAS" },
    { "REPLY TOO LONG", "RESPOSTA LONGA DEMAIS" },
    { "REPLY TOO LONG: SEE MUSE APP", "RESPOSTA LONGA: VEJA NO APP" },
    { "REPLY BUFFER LIMIT - TRY AGAIN", "LIMITE DE RESPOSTA - TENTE DE NOVO" },
    { "MUSE REPLY ACCESS DENIED (403)", "ACESSO NEGADO PELO MUSE (403)" },
    { "MUSE REPLY AUTH REQUIRED (401)", "O MUSE PEDIU LOGIN (401)" },
    { "CAN'T SUBSCRIBE TO MUSE", "SEM RECEBER MENSAGENS DO MUSE" },
    { "CAN'T KEEP UP", "NÃO ESTOU DANDO CONTA" },
    { "OUT OF MEMORY", "SEM MEMÓRIA" },
    /* Live calls */
    { "Connecting to Muse...", "CONECTANDO AO MUSE..." },
    { "Hanging up...", "DESLIGANDO..." },
    { "Hold yellow to talk", "SEGURE O AMARELO PARA FALAR" },
    { "In a call, press to hang up", "EM CHAMADA - APERTE P/ DESLIGAR" },
    /* Buttons and power */
    { "Speaker on", "ALTO-FALANTE LIGADO" },
    { "Speaker off", "ALTO-FALANTE DESLIGADO" },
    { "Hold to mute", "SEGURE PARA SILENCIAR" },
    { "Hold to unmute", "SEGURE PARA ATIVAR O SOM" },
    { "Hold to power off", "SEGURE PARA DESLIGAR" },
    { "Goodbye!", "TCHAU!" },
    { "Couldn't power off", "NÃO DEU PARA DESLIGAR" },
    { "Phone setup on", "CONFIG. PELO CELULAR LIGADA" },
    { "Phone setup: %s", "CONFIG. CELULAR: %s" },
    { "Phone setup off", "CONFIG. PELO CELULAR DESLIGADA" },
    { "Resetting...", "REDEFININDO..." },
    { "RESTARTING...", "REINICIANDO..." },
};

/* The button menu (muse_menu.c), the pairing card (muse_ui.c), the latest
 * reply page and the touch settings pages: sentence case, in Montserrat
 * with its Portuguese letters (fonts/muse_font_pt_<px>.c). */
static const muse_lang_entry_t MENU[] = {
    /* Rows */
    { "Volume", "Volume" },
    { "Speaker", "Alto-falante" },
    { "Brightness", "Brilho" },
    { "Mic gain", "Ganho do mic" },
    { "Auto-sleep", "Repouso automático" },
    { "Text size", "Tamanho do texto" },
    { "Phone setup", "Config. pelo celular" },
    { "Status", "Status" },
    { "Battery", "Bateria" },
    { "Reset pairing", "Refazer pareamento" },
    { "Screen off", "Apagar a tela" },
    { "Power off", "Desligar" },
    { "Close menu", "Fechar menu" },
    /* What the talk button does */
    { "Change", "Mudar" },
    { "Toggle", "Alternar" },
    { "Open", "Abrir" },
    { "Select", "Escolher" },
    { "Close", "Fechar" },
    { "Back", "Voltar" },
    { "Reset", "Redefinir" },
    { "Cancel", "Cancelar" },
    { "Esc Back", "Esc Voltar" },
    { "Esc Cancel", "Esc Cancelar" },
    { LV_SYMBOL_DOWN " Down", LV_SYMBOL_DOWN " Descer" },
    { "Down " LV_SYMBOL_RIGHT, "Descer " LV_SYMBOL_RIGHT },
    /* Values */
    { "On", "Ligado" },
    { "Off", "Desligado" },
    { "Not set", "Não definido" },
    { "Joining", "Entrando" },
    { "Failed", "Falhou" },
    { "Not found", "Não encontrada" },
    { "Never", "Nunca" },
    { "30 s", "30 s" },
    { "1 min", "1 min" },
    { "2 min", "2 min" },
    { "5 min", "5 min" },
    { "10 min", "10 min" },
    { "Small", "Pequeno" },
    { "Medium", "Médio" },
    { "Large", "Grande" },
    { "Extra small", "Muito pequeno" },
    { "Extra large", "Muito grande" },
    { "Custom", "Personalizado" },
    /* Titles: the menu's, upper case; the others are their rows' names above */
    { "MENU", "MENU" },
    { "MENU  ^v Move  <> Change", "MENU  ^v Mover  <> Mudar" },
    /* Pages, their columns lined up as in the English */
    { "Wi-Fi %s\nIP    %s\nLink  %s\nMuse  %s\nPhone %s\nPower %s\nVer   %s", "Wi-Fi %s\nIP    %s\nLink  %s\nMuse  %s\nCel   %s\nEnerg %s\nVer   %s" },
    { "off", "desl." },
    { "offline", "offline" },
    { "Connected", "Conectado" },
    { "Starting", "Iniciando" },
    { "Ready to pair", "Pronto para parear" },
    { "App connected", "App conectado" },
    { "Confirm pairing", "Confirme o pareamento" },
    { "Connecting", "Conectando" },
    { "Online", "Online" },
    { "Offline", "Offline" },
    { "Error", "Erro" },
    { "Not set up", "Não configurado" },
    { "Saved", "Salvo" },
    { "Can't connect", "Sem conexão" },
    { "Unplug USB to\nmeasure how\nlong the\nbattery lasts.", "Tire o USB\npara medir\nquanto a\nbateria dura." },
    { "%s %s\nBatt  %d>%d%%\nRate  %s\nFull  %s\nOff   %s\nSleep %s\nWakes %s\nBusy  %s", "%s %s\nBat   %d>%d%%\nTaxa  %s\nCheia %s\nApag  %s\nSono  %s\nAcord %s\nOcup  %s" },
    { "On batt", "Na bateria" },
    { "Last run", "Última" },
    { "Turn Muse off?\n\nPress the %s button to turn it back on.", "Desligar o Muse?\n\nAperte o botão %s para religar." },
    { "Forget Wi-Fi and the Muse app pairing, then restart?", "Esquecer o Wi-Fi e o pareamento do app Muse e reiniciar?" },
    /* The pairing card */
    { "Pairing code", "Código de pareamento" },
    { "Enter on phone", "Digite no celular" },
    { "Enter it on your phone", "Digite no seu celular" },
    { "Press", "Aperte" },
    { "Press button", "Aperte o botão" },
    { "%s button", "Botão %s" },
    { "Press the %s button", "Aperte o botão %s" },
    { "Muse app", "App Muse" },
    { "Pair with Muse", "Parear com o app Muse" },
    { "Confirm", "Confirmar" },
    { "Tap Confirm to pair", "Toque em Confirmar" },
    /* The latest reply page (muse_latest_reply.c) */
    { "LATEST REPLY", "ÚLTIMA RESPOSTA" },
    { "No reply yet", "Ainda sem resposta" },
    { "New reply", "Nova resposta" },
    { "Latest reply unavailable", "Última resposta indisponível" },
    /* The touch settings pages (muse_settings_ui.c) */
    { "Settings", "CONFIGURAÇÕES" },
    { "Run apps", "Rodar apps" },
    { "Apps", "Apps" },
    { "Muse", "Muse" },
    { "Bluetooth", "Bluetooth" },
    { "Screen", "Tela" },
    { "Sound", "Som" },
    { "Sleep", "Repouso" },
    { "Phone camera", "Câmera do celular" },
    { "Not nearby", "Fora de alcance" },
    { "Mic only", "Só microfone" },
    { "No audio", "Sem áudio" },
    { "Muted", "Mudo" },
    { "Ready", "Pronto" },
    { "No phone", "Sem celular" },
    { "30 seconds", "30 segundos" },
    { "1 minute", "1 minuto" },
    { "2 minutes", "2 minutos" },
    { "5 minutes", "5 minutos" },
    { "Show", "Mostrar" },
    { "Hide", "Ocultar" },
    { "Password", "Senha" },
    { "Empty if it's open", "Vazio se for aberta" },
    { "Other network", "Outra rede" },
    { "Network name", "Nome da rede" },
    { "Saved networks", "Redes salvas" },
    { "Tap to forget", "Toque para esquecer" },
    { "Hidden", "Oculta" },
    { "saved", "salva" },
    { "secured", "protegida" },
    { "open", "aberta" },
    { "saved  ", "salva  " },
    { "open  ", "aberta  " },
    { "No networks found", "Nenhuma rede encontrada" },
    { "WI-FI", "WI-FI" },
    { LV_SYMBOL_REFRESH "  Scan for networks", LV_SYMBOL_REFRESH "  Procurar redes" },
    { "Other network...", "Outra rede..." },
    { "MAC address", "Endereço MAC" },
    { "Muse remembers up to 8 networks and joins the strongest one in range. Tap a saved one twice to forget it.", "O Muse lembra até 8 redes e entra na de sinal mais forte. Toque duas vezes numa rede salva para esquecê-la." },
    { "Wi-Fi is off", "Wi-Fi desligado" },
    { "No saved networks. Scan and pick one.", "Nenhuma rede salva. Procure e escolha uma." },
    { "Joining %s\n%s", "Entrando em %s\n%s" },
    { "Connected to %s\n%s", "Conectado a %s\n%s" },
    { "Connected to %s\n%s  -  %d dBm", "Conectado a %s\n%s  -  %d dBm" },
    { "No saved network nearby\nLooking again within a minute", "Nenhuma rede salva por perto\nProcurando de novo em até 1 minuto" },
    { "Couldn't join %s\n%s", "Não deu para entrar em %s\n%s" },
    { "Scanning...", "Procurando..." },
    { "PROXY", "PROXY" },
    { "Configure Proxy", "Configurar proxy" },
    { "Port", "Porta" },
    { "Username", "Usuário" },
    { "Save", "Salvar" },
    { "Proxy server", "Servidor proxy" },
    { "Host name or IP", "Nome do host ou IP" },
    { "Proxy port", "Porta do proxy" },
    { "Proxy username", "Usuário do proxy" },
    { "Proxy password", "Senha do proxy" },
    { "Invalid; select mode", "Inválido; escolha o modo" },
    { "Check server, port and authentication", "Confira servidor, porta e autenticação" },
    { "Saving...", "Salvando..." },
    { "Save failed; try again", "Não deu para salvar; tente de novo" },
    { "Busy or network forgotten; try again", "Ocupado ou rede esquecida; tente de novo" },
    { "Cloud connections use this network's proxy. Local traffic stays direct.", "As conexões com a nuvem usam o proxy desta rede. O tráfego local continua direto." },
    { "SDK token", "Token do SDK" },
    { "Empty keeps the current one; a new one restarts", "Vazio mantém o atual; um novo reinicia" },
    { "Muse server", "Servidor do Muse" },
    { "Empty for the default", "Vazio para o padrão" },
    { "VM ID", "ID da VM" },
    { "Optional", "Opcional" },
    { "Device token", "Token do aparelho" },
    { "Empty keeps the current one", "Vazio mantém o atual" },
    { "Resetting...", "Redefinindo..." },
    { "Tap again to reset", "Toque de novo para redefinir" },
    { "MUSE", "MUSE" },
    { "Server", "Servidor" },
    { "Test connection", "Testar conexão" },
    { "not paired", "não pareado" },
    { "paired", "pareado" },
    { "paired with another SDK token, pair again to use this one", "pareado com outro token do SDK; pareie de novo para usar este" },
    { "Muse app: %s\n%s", "App Muse: %s\n%s" },
    { "Set here", "Definido aqui" },
    { "Set", "Definido" },
    { "Not a token", "Não é um token" },
    { "Not allowed", "Não permitido" },
    { "Not saved", "Não salvo" },
    { "Forget paired phones", "Esquecer celulares pareados" },
    { "Visible as %s", "Visível como %s" },
    { "Phone connected\n%s", "Celular conectado\n%s" },
    { "Paired", "Pareado" },
    { "Waiting for pairing", "Aguardando pareamento" },
    { "Voice notes", "Mensagens de voz" },
    { "Off: hold yellow to talk live, release to listen; blue ends the call. On: hold yellow to send a voice note. Applies to the next call.", "Desligado: segure o amarelo para falar ao vivo, solte para ouvir; o azul encerra a chamada. Ligado: segure o amarelo para mandar uma mensagem de voz. Vale a partir da próxima chamada." },
    { "Mic level", "Nível do mic" },
    { "Talk at arm's length: the bar should reach green (-30 to -15 dBFS) without going orange.", "Fale a um braço de distância: a barra deve chegar ao verde (-30 a -15 dBFS) sem passar para o laranja." },
    { LV_SYMBOL_EYE_CLOSE "  Sleep now", LV_SYMBOL_EYE_CLOSE "  Apagar agora" },
    { "Screen timeout on battery", "Tempo limite da tela na bateria" },
    { "On USB the screen stays on, charging or charged. Tap the screen, press a button or plug in USB to wake.", "No USB a tela fica acesa, carregando ou já carregada. Toque na tela, aperte um botão ou conecte o USB para acordar." },
    { "Used", "Usado" },
    { "A full charge", "Carga completa" },
    { "Chip asleep", "Chip dormindo" },
    { "Wakes", "Despertares" },
    { "CPU busy", "CPU ocupada" },
    { LV_SYMBOL_REFRESH "  Start over", LV_SYMBOL_REFRESH "  Recomeçar" },
    { "Measures from unplugging USB until it's plugged back in. The gauge moves in 1% steps, so give it a few hours. Chip asleep is time in light sleep; CPU busy is time a core was running a task.", "Mede do momento em que o USB sai até ele voltar. O medidor anda de 1% sem frações, então espere algumas horas. Chip dormindo é o tempo em sono leve; CPU ocupada é o tempo em que um núcleo executou uma tarefa." },
    { "%d h %d min", "%d h %d min" },
    { "%d min", "%d min" },
    { "No battery", "Sem bateria" },
    { "Unplug USB to start measuring.", "Tire o USB para começar a medir." },
    { "On battery for %s", "Na bateria há %s" },
    { "Last run: %s on battery", "Última vez: %s na bateria" },
    { "None", "Nada" },
    { "lasts ~%d h", "dura ~%d h" },
    { "measuring", "medindo" },
    { "%d%% so far", "%d%% até agora" },
    { "Also kept awake by: %s", "Também acordado por: %s" },
    { LV_SYMBOL_POWER "  Power off", LV_SYMBOL_POWER "  Desligar" },
    { "Restart", "Reiniciar" },
};
#elif CONFIG_MUSE_UI_LANG_ZH_TW
/* Traditional Chinese (Taiwan). The English keys are the Portuguese
 * table's, in its order, then the settings pages that table lacks.
 * Hanzi come from the caption font (Noto Sans TC 16 px,
 * CONFIG_MUSE_CJK_FONT_NOTO_TC); beside Montserrat 20, the menu and
 * settings pages' size, from fonts/muse_font_zhtw_20.c first. On the
 * pages with lined-up columns a hanzi is two cells wide. The power label
 * beside the top row's icons stays ASCII, as a small screen's: it is unscii 8,
 * and 16 px hanzi there would run into the state under it. */
static const muse_lang_entry_t STATUS[] = {
    { "Waking up", "啟動中" },
    { "READY", "待命中" },
    { "Ready", "待命中" },
    { "Error", "發生錯誤" },
    { "Goodbye", "再見" },
    { "Wi-Fi off", "Wi-Fi 已關閉" },
    { "Set up Wi-Fi", "請設定 Wi-Fi" },
    { "No Wi-Fi", "沒有 Wi-Fi" },
    { "Reconnecting", "重新連線中" },
    { "Connecting", "連線中" },
    { "Can't reach Muse", "連不上 Muse" },
    { "USB power", "USB" },
    { "Charging %d%%", "+%d%%" },
    { "Battery %d%%", "%d%%" },
};

static const muse_lang_entry_t MESSAGES[] = {
    { "Waking up...", "啟動中..." },
    { "LISTENING...", "聆聽中..." },
    { "Recording...", "錄音中..." },
    { "LISTENING %.1fs", "聆聽中 %.1fs" },
    { "Recording %.1fs", "錄音中 %.1fs" },
    { "Sending voice note", "正在送出語音" },
    { "Note sent, waiting for Muse", "已送出，等 Muse 回覆" },
    { "Hold to talk", "按住久一點再說話" },
    { "Record a longer note", "請說久一點" },
    { "Microphone error, try again", "麥克風出錯，請再試一次" },
    { "SET UP MUSE FIRST", "請先設定 Muse" },
    { "Set up Muse first", "請先設定 Muse" },
    { "Not now", "先不要" },
    { "No Wi-Fi", "沒有 Wi-Fi" },
    { "Audio didn't start", "聲音沒有啟動" },
    { "Muse has an answer", "Muse 有回覆了" },
    { "No reply yet", "還沒有回覆" },
    { "One moment...", "請稍候..." },
    { "Input lost, press again", "沒收到，請再按一次" },
    { "Mic buffer full, release and retry", "錄太久了，放開再試一次" },
    { "Reply missed, hold to try again", "漏掉回覆，按住再問一次" },
    { "Couldn't save the note", "語音存不起來" },
    { "Saved, will try again", "已存下，稍後再試" },
    { "Saved, sends when online", "已存下，連上網就送出" },
    { "Sending saved note", "正在送出存下的語音" },
    { "Saved note sent", "存下的語音已送出" },
    { "COULDN'T SEND A SAVED NOTE", "存下的語音送不出去" },
    { "Saved note: will try again", "存下的語音：稍後再試" },
    { "Notes still waiting to send", "還有語音等著送出" },
    { "MAY HAVE SENT - SEE MUSE APP", "可能已送出，請看 Muse App" },
    { "CAN'T REACH MUSE", "連不上 Muse" },
    { "Can't reach Muse", "連不上 Muse" },
    { "MUSE NOT SET UP", "還沒設定 Muse" },
    { "LOST CONNECTION TO MUSE", "跟 Muse 的連線斷了" },
    { "NO REPLY FROM MUSE", "Muse 沒有回覆" },
    { "DIDN'T CATCH THAT", "沒聽清楚，請再說一次" },
    { "Didn't catch that", "沒聽清楚，請再說一次" },
    { "Missed that. Say it again.", "沒聽清楚，請再說一次" },
    { "MUSE STOPPED LISTENING", "Muse 停止聆聽了" },
    { "MUSE COULDN'T LISTEN", "Muse 沒辦法聆聽" },
    { "MUSE DIDN'T TAKE IT", "Muse 沒有收到" },
    { "INTERRUPTED", "已中斷" },
    { "CANCELLED", "已取消" },
    { "SETTINGS CHANGED", "設定已變更" },
    { "REPLY TOO LONG", "回覆太長" },
    { "REPLY TOO LONG: SEE MUSE APP", "回覆太長，請看 Muse App" },
    { "REPLY BUFFER LIMIT - TRY AGAIN", "回覆放不下，請再試一次" },
    { "MUSE REPLY ACCESS DENIED (403)", "Muse 拒絕存取 (403)" },
    { "MUSE REPLY AUTH REQUIRED (401)", "Muse 要求重新登入 (401)" },
    { "CAN'T SUBSCRIBE TO MUSE", "收不到 Muse 的訊息" },
    { "CAN'T KEEP UP", "處理不過來" },
    { "OUT OF MEMORY", "記憶體不足" },
    { "Connecting to Muse...", "正在接通 Muse..." },
    { "Hanging up...", "掛斷中..." },
    { "Hold yellow to talk", "按住黃鍵說話" },
    { "In a call, press to hang up", "通話中，按一下掛斷" },
    { "Speaker on", "喇叭已開" },
    { "Speaker off", "喇叭已關" },
    { "Hold to mute", "按住可靜音" },
    { "Hold to unmute", "按住可取消靜音" },
    { "Hold to power off", "按住可關機" },
    { "Goodbye!", "再見！" },
    { "Couldn't power off", "關機失敗" },
    { "Phone setup on", "手機設定已開啟" },
    { "Phone setup: %s", "手機設定：%s" },
    { "Phone setup off", "手機設定已關閉" },
    { "Resetting...", "重設中..." },
    { "RESTARTING...", "重新啟動中..." },
};

static const muse_lang_entry_t MENU[] = {
    { "Volume", "音量" },
    { "Speaker", "喇叭" },
    { "Brightness", "亮度" },
    { "Mic gain", "麥克風音量" },
    { "Auto-sleep", "自動休眠" },
    { "Text size", "文字大小" },
    { "Phone setup", "手機設定" },
    { "Status", "狀態" },
    { "Battery", "電池" },
    { "Reset pairing", "重設配對" },
    { "Screen off", "關閉螢幕" },
    { "Power off", "關機" },
    { "Close menu", "關閉選單" },
    { "Change", "變更" },
    { "Toggle", "切換" },
    { "Open", "開啟" },
    { "Select", "選擇" },
    { "Close", "關閉" },
    { "Back", "返回" },
    { "Reset", "重設" },
    { "Cancel", "取消" },
    { "Esc Back", "Esc 返回" },
    { "Esc Cancel", "Esc 取消" },
    { LV_SYMBOL_DOWN " Down", LV_SYMBOL_DOWN " 往下" },
    { "Down " LV_SYMBOL_RIGHT, "往下 " LV_SYMBOL_RIGHT },
    { "On", "開" },
    { "Off", "關" },
    { "Not set", "未設定" },
    { "Joining", "加入中" },
    { "Failed", "失敗" },
    { "Not found", "找不到" },
    { "Never", "永不" },
    { "30 s", "30 秒" },
    { "1 min", "1 分" },
    { "2 min", "2 分" },
    { "5 min", "5 分" },
    { "10 min", "10 分" },
    { "Small", "小" },
    { "Medium", "中" },
    { "Large", "大" },
    { "Extra small", "特小" },
    { "Extra large", "特大" },
    { "Custom", "自訂" },
    { "MENU", "選單" },
    { "MENU  ^v Move  <> Change", "選單  ^v 移動  <> 變更" },
    { "Wi-Fi %s\nIP    %s\nLink  %s\nMuse  %s\nPhone %s\nPower %s\nVer   %s", "Wi-Fi %s\nIP    %s\n連線  %s\nMuse  %s\n手機  %s\n電源  %s\n版本  %s" },
    { "off", "關" },
    { "offline", "離線" },
    { "Connected", "已連線" },
    { "Starting", "啟動中" },
    { "Ready to pair", "可以配對了" },
    { "App connected", "App 已連上" },
    { "Confirm pairing", "請確認配對" },
    { "Connecting", "連線中" },
    { "Online", "已上線" },
    { "Offline", "離線" },
    { "Error", "錯誤" },
    { "Not set up", "尚未設定" },
    { "Saved", "已儲存" },
    { "Can't connect", "連不上" },
    { "Unplug USB to\nmeasure how\nlong the\nbattery lasts.", "拔掉 USB\n就會開始\n測量電池\n能用多久。" },
    { "%s %s\nBatt  %d>%d%%\nRate  %s\nFull  %s\nOff   %s\nSleep %s\nWakes %s\nBusy  %s", "%s %s\n電量  %d>%d%%\n耗電  %s\n滿電  %s\n關機  %s\n睡眠  %s\n喚醒  %s\n忙碌  %s" },
    { "On batt", "用電池" },
    { "Last run", "上一次" },
    { "Turn Muse off?\n\nPress the %s button to turn it back on.", "要關機嗎？\n\n按 %s 鍵可以再開機。" },
    { "Forget Wi-Fi and the Muse app pairing, then restart?", "要清除 Wi-Fi 與 Muse App 的配對，然後重新啟動嗎？" },
    { "Pairing code", "配對碼" },
    { "Enter on phone", "在手機上輸入" },
    { "Enter it on your phone", "請在手機上輸入" },
    { "Press", "請按" },
    { "Press button", "請按按鍵" },
    { "%s button", "%s 鍵" },
    { "Press the %s button", "請按 %s 鍵" },
    { "Muse app", "Muse App" },
    { "Pair with Muse", "與 Muse App 配對" },
    { "Confirm", "確認" },
    { "Tap Confirm to pair", "點「確認」完成配對" },
    { "LATEST REPLY", "最新回覆" },
    { "No reply yet", "還沒有回覆" },
    { "New reply", "有新回覆" },
    { "Latest reply unavailable", "讀不到最新回覆" },
    { "Settings", "設定" },
    { "Run apps", "執行小程式" },
    { "Apps", "小程式" },
    { "Muse", "Muse" },
    { "Bluetooth", "藍牙" },
    { "Screen", "螢幕" },
    { "Sound", "聲音" },
    { "Sleep", "休眠" },
    { "Phone camera", "手機相機" },
    { "Not nearby", "不在附近" },
    { "Mic only", "只有麥克風" },
    { "No audio", "沒有聲音" },
    { "Muted", "已靜音" },
    { "Ready", "已就緒" },
    { "No phone", "沒有手機" },
    { "30 seconds", "30 秒" },
    { "1 minute", "1 分鐘" },
    { "2 minutes", "2 分鐘" },
    { "5 minutes", "5 分鐘" },
    { "Show", "顯示" },
    { "Hide", "隱藏" },
    { "Password", "密碼" },
    { "Empty if it's open", "沒有密碼就留空" },
    { "Other network", "其他網路" },
    { "Network name", "網路名稱" },
    { "Saved networks", "已儲存的網路" },
    { "Tap to forget", "點一下可移除" },
    { "Hidden", "隱藏的網路" },
    { "saved", "已儲存" },
    { "secured", "有密碼" },
    { "open", "無密碼" },
    { "saved  ", "已儲存  " },
    { "open  ", "無密碼  " },
    { "No networks found", "找不到網路" },
    { "WI-FI", "WI-FI" },
    { LV_SYMBOL_REFRESH "  Scan for networks", LV_SYMBOL_REFRESH "  搜尋網路" },
    { "Other network...", "其他網路..." },
    { "MAC address", "MAC 位址" },
    { "Muse remembers up to 8 networks and joins the strongest one in range. Tap a saved one twice to forget it.", "最多可記住 8 個網路，會自動連上訊號最強的那個。對已儲存的網路點兩下可以移除。" },
    { "Wi-Fi is off", "Wi-Fi 已關閉" },
    { "No saved networks. Scan and pick one.", "還沒有儲存的網路，請搜尋後選一個。" },
    { "Joining %s\n%s", "正在加入 %s\n%s" },
    { "Connected to %s\n%s", "已連上 %s\n%s" },
    { "Connected to %s\n%s  -  %d dBm", "已連上 %s\n%s  -  %d dBm" },
    { "No saved network nearby\nLooking again within a minute", "附近沒有已儲存的網路\n一分鐘內會再找一次" },
    { "Couldn't join %s\n%s", "無法加入 %s\n%s" },
    { "Scanning...", "搜尋中..." },
    { "PROXY", "代理伺服器" },
    { "Configure Proxy", "設定代理伺服器" },
    { "Port", "連接埠" },
    { "Username", "使用者名稱" },
    { "Save", "儲存" },
    { "Proxy server", "代理伺服器" },
    { "Host name or IP", "主機名稱或 IP" },
    { "Proxy port", "代理連接埠" },
    { "Proxy username", "代理使用者名稱" },
    { "Proxy password", "代理密碼" },
    { "Invalid; select mode", "格式不對，請選擇模式" },
    { "Check server, port and authentication", "請檢查伺服器、連接埠與帳號密碼" },
    { "Saving...", "儲存中..." },
    { "Save failed; try again", "儲存失敗，請再試一次" },
    { "Busy or network forgotten; try again", "忙碌中或網路已移除，請再試一次" },
    { "Cloud connections use this network's proxy. Local traffic stays direct.", "連到雲端時會走這個網路的代理伺服器，區域網路內的連線維持直連。" },
    { "SDK token", "SDK 通行碼" },
    { "Empty keeps the current one; a new one restarts", "留空就沿用目前的；填新的會重新啟動" },
    { "Muse server", "Muse 伺服器" },
    { "Empty for the default", "留空使用預設值" },
    { "VM ID", "VM ID" },
    { "Optional", "可不填" },
    { "Device token", "裝置通行碼" },
    { "Empty keeps the current one", "留空就沿用目前的" },
    { "Resetting...", "重設中..." },
    { "Tap again to reset", "再點一次確定重設" },
    { "MUSE", "MUSE" },
    { "Server", "伺服器" },
    { "Test connection", "測試連線" },
    { "not paired", "尚未配對" },
    { "paired", "已配對" },
    { "paired with another SDK token, pair again to use this one", "配對時用的是另一組 SDK 通行碼，要用這組請重新配對" },
    { "Muse app: %s\n%s", "Muse App：%s\n%s" },
    { "Set here", "在這裡設定的" },
    { "Set", "已設定" },
    { "Not a token", "不是通行碼" },
    { "Not allowed", "不允許" },
    { "Not saved", "沒有儲存" },
    { "Forget paired phones", "移除已配對的手機" },
    { "Visible as %s", "顯示名稱：%s" },
    { "Phone connected\n%s", "手機已連上\n%s" },
    { "Paired", "已配對" },
    { "Waiting for pairing", "等待配對" },
    { "Voice notes", "語音訊息" },
    { "Off: hold yellow to talk live, release to listen; blue ends the call. On: hold yellow to send a voice note. Applies to the next call.", "關：按住黃鍵即時說話，放開聽回覆，藍鍵掛斷。開：按住黃鍵送出語音訊息。下一次通話起生效。" },
    { "Mic level", "麥克風音量" },
    { "Talk at arm's length: the bar should reach green (-30 to -15 dBFS) without going orange.", "隔一隻手臂的距離說話：音量條到綠色（-30 到 -15 dBFS）、不變成橘色最剛好。" },
    { LV_SYMBOL_EYE_CLOSE "  Sleep now", LV_SYMBOL_EYE_CLOSE "  立刻休眠" },
    { "Screen timeout on battery", "用電池時多久關螢幕" },
    { "On USB the screen stays on, charging or charged. Tap the screen, press a button or plug in USB to wake.", "接著 USB 時螢幕會一直亮著。點螢幕、按按鍵或接上 USB 都能喚醒。" },
    { "Used", "已使用" },
    { "A full charge", "充滿一次" },
    { "Chip asleep", "晶片睡眠" },
    { "Wakes", "喚醒次數" },
    { "CPU busy", "CPU 忙碌" },
    { LV_SYMBOL_REFRESH "  Start over", LV_SYMBOL_REFRESH "  重新測量" },
    { "Measures from unplugging USB until it's plugged back in. The gauge moves in 1% steps, so give it a few hours. Chip asleep is time in light sleep; CPU busy is time a core was running a task.", "從拔掉 USB 量到再接上為止。電量一次只跳 1%，請放幾個小時再看。「晶片睡眠」是淺睡的時間；「CPU 忙碌」是處理器在工作的時間。" },
    { "%d h %d min", "%d 小時 %d 分" },
    { "%d min", "%d 分" },
    { "No battery", "沒有電池" },
    { "Unplug USB to start measuring.", "拔掉 USB 就會開始測量。" },
    { "On battery for %s", "已用電池 %s" },
    { "Last run: %s on battery", "上一次：用電池 %s" },
    { "None", "無" },
    { "lasts ~%d h", "約可用 %d 小時" },
    { "measuring", "測量中" },
    { "%d%% so far", "目前用了 %d%%" },
    { "Also kept awake by: %s", "另外讓它醒著的還有：%s" },
    { LV_SYMBOL_POWER "  Power off", LV_SYMBOL_POWER "  關機" },
    { "Restart", "重新啟動" },
    /* Pages the Portuguese table doesn't have. */
    { "Live call", "即時通話" },
    { "Watch face", "錶面" },
    { "Display", "顯示" },
    { "Appearance", "外觀" },
    { "Avatar", "頭像" },
    { "Passcode", "密碼鎖" },
    { "Talk", "說話方式" },
    { "Chat", "聊天" },
    { "About", "關於" },
    { "Developer", "開發人員" },
    { "Side", "副對話" },
    { "Main", "主對話" },
    { "Both", "都可以" },
    { "Button", "按鍵" },
    { "Start", "開始" },
    { "End", "掛斷" },
    { "Tap again", "再點一次" },
    { "Unplug first", "請先拔 USB" },
    { "Not connected", "未連線" },
    { "Orientation", "方向" },
    { "Upright", "直立" },
    { "Auto", "自動" },
    { "Set upright", "設為直立" },
    { "Use Auto and hold upright", "請選自動並拿直" },
    { "Upright saved", "已記住直立方向" },
    { "In Auto, hold the screen upright for one second, then tap Set upright.", "選「自動」後把螢幕拿直一秒，再點「設為直立」。" },
    { "Screen timeout", "多久關螢幕" },
    { "10 seconds", "10 秒" },
    { "Sleep when charged", "充飽後休眠" },
    { "Always", "一律" },
    { "Never keeps a lit screen on from when the charger reports full until USB is unplugged.", "選「永不」：充飽後螢幕會一直亮到拔掉 USB。" },
    { "On USB the screen times out as on battery. Tap the screen, press a button or plug in USB to wake.", "接著 USB 時螢幕也會照設定的時間關閉。點螢幕、按按鍵或接上 USB 都能喚醒。" },
    { "Rotation", "旋轉" },
    { "Lift to wake", "抬起喚醒" },
    { "Face-down quiet", "蓋著靜音" },
    { "Lift to wake: lift and tilt the screen toward you. Face-down quiet silences playback until you turn it back. Motion controls use extra battery and cannot wake a powered-off device.", "抬起喚醒：拿起來把螢幕轉向自己。蓋著靜音：螢幕朝下時停止播放，翻回來才繼續。動作控制比較耗電，關機後不能用動作喚醒。" },
    { "Pixel Muse", "像素 Muse" },
    { "My Muse", "我的 Muse" },
    { "Size", "大小" },
    { "Automatic", "自動" },
    { "Dark", "深色" },
    { "Light", "淺色" },
    { "APPEARANCE", "外觀" },
    { "Theme", "主題" },
    { "Could not save appearance", "外觀儲存失敗" },
    { "Automatic follows the content background when available.", "「自動」會盡量跟著內容的背景色。" },
    { "AVATAR", "頭像" },
    { "Source", "來源" },
    { "Built-in", "內建" },
    { "Local Pixel Pack", "本機像素包" },
    { "Refresh now", "立刻更新" },
    { "Clear saved avatar", "清除已存的頭像" },
    { "Could not save avatar source", "頭像來源儲存失敗" },
    { "No matching pixel pack", "沒有對應的像素包" },
    { "Main chat", "主對話" },
    { "Side chat", "副對話" },
    { "New side chat", "開新的副對話" },
    { "Where your voice notes go. A side chat keeps them out of your main chat in the Muse app; New side chat starts another.", "選擇語音訊息要送到哪裡。送到副對話就不會混進 Muse App 的主對話；「開新的副對話」會另開一個。" },
    { "Screen and button", "螢幕和按鍵" },
    { "Screen only", "只用螢幕" },
    { "Button only", "只用按鍵" },
    { "Hold Muse on the screen, or the %s button, to talk.", "按住螢幕上的 Muse，或按住 %s 鍵就能說話。" },
    { "Vibrate to talk", "開始聆聽時震動" },
    { "A short buzz when Muse starts listening.", "Muse 開始聆聽時短震一下。" },
    { "Wake word", "喚醒詞" },
    { "Turn passcode on", "開啟密碼鎖" },
    { "Lock", "上鎖時機" },
    { "After 5 min", "5 分鐘後" },
    { "Change passcode", "變更密碼" },
    { "Change code", "變更密碼" },
    { "Model", "型號" },
    { "FW", "韌體" },
    { "Last reset", "上次重啟原因" },
    { "Power on", "開機" },
    { "Crash", "當機" },
    { "Watchdog", "卡住後自動重啟" },
    { "Wake from sleep", "從睡眠喚醒" },
    { "Low voltage", "電壓不足" },
    { "Other", "其他" },
    { "Muse Gadgets. Developer mode is on.", "Muse Gadgets，開發人員模式已開啟。" },
    { "Muse Gadgets. Tap FW five times for developer mode.", "Muse Gadgets。連點「韌體」五下可開啟開發人員模式。" },
    { "Developer mode on", "開發人員模式已開啟" },
    { "Developer mode", "開發人員模式" },
    { "Free memory", "可用記憶體" },
    { "Up", "已開機" },
    { "Tests", "測試" },
    { "Tap again to restart", "再點一次重新啟動" },
    { "Restarting...", "重新啟動中..." },
    { "Switch to OpenAI", "切換到 OpenAI" },
    { "Switching...", "切換中..." },
    { "Not installed", "還沒安裝" },
    { "Couldn't switch", "切換失敗" },
    { "Ask Muse for an image", "請 Muse 畫一張圖" },
    { "No tests on this board.", "這塊板子沒有測試項目。" },
    { "Set up with phone", "用手機設定" },
    { "Pauses Muse for up to 3 minutes.", "設定期間 Muse 會暫停，最多 3 分鐘。" },
    { "Turn on Wi-Fi first.", "請先開啟 Wi-Fi。" },
    { "Starting phone setup...", "正在啟動手機設定..." },
    { "Looking for nearby networks...", "正在搜尋附近的網路..." },
    { "Checking the connection...", "正在確認連線..." },
    { "Connected and saved.\nYour phone can leave setup.", "已連線並儲存。\n手機可以離開設定頁了。" },
    { "Could not connect. Check the network name and password, then try again.", "連不上。請檢查網路名稱和密碼後再試一次。" },
    { "Setup timed out. Go back and start again for a new code.", "設定逾時。請返回重新開始，取得新的代碼。" },
    { "Setup cancelled.", "已取消設定。" },
    { "Turn on Wi-Fi and finish any calls or scans before trying again.", "請先開啟 Wi-Fi，並等通話或搜尋結束後再試。" },
    { "Could not save the network.", "網路儲存失敗。" },
    { "Could not start setup. Go back and try again.", "無法開始設定。請返回再試一次。" },
    { "No page? Open http://192.168.4.1\nBack to cancel", "沒跳出頁面？請開 http://192.168.4.1\n返回即可取消" },
    { "Join this Wi-Fi network?", "要加入這個 Wi-Fi 網路嗎？" },
    { "Password supplied", "已提供密碼" },
    { "No password", "沒有密碼" },
    { "Join network", "加入網路" },
    { "Back to cancel", "返回即可取消" },
    { "Confirm within", "請在時間內確認" },
    { "Join with your phone", "用手機加入" },
    { "Manual: HTTP CONNECT", "手動：HTTP CONNECT" },
    { "Manual: SOCKS5", "手動：SOCKS5" },
    { "Pair with the Muse app to use your account; a device token here overrides it, and a long one is easier to send over Bluetooth. The VM ID picks one of your VMs. The SDK token is from gadgets.muse.ai; one set here replaces the firmware's. It shows as its length and the start of its SHA-256, never any of it. Reset pairing is on the Bluetooth page.", "用 Muse App 配對就會使用你的帳號；在這裡填裝置通行碼會蓋過它，通行碼很長，用藍牙傳比較方便。VM ID 用來指定你的其中一台 VM。SDK 通行碼從 gadgets.muse.ai 取得，在這裡填的會取代韌體內建的；畫面只顯示它的長度與 SHA-256 的開頭，不會顯示內容。重設配對在藍牙頁。" },
    { "When on, Muse is visible to phones nearby. Set up Wi-Fi and your Muse account in the Muse app, or open tools/muse/ble_setup.html in Chrome, connect, and enter the code Muse shows to pair. Once set up, it takes Wi-Fi and account changes for 10 min after you turn it on.", "開啟後，附近的手機找得到這台裝置。可以在 Muse App 設定 Wi-Fi 與帳號，或用 Chrome 開 tools/muse/ble_setup.html，連線後輸入裝置顯示的代碼來配對。設定完成後，每次開啟的 10 分鐘內可以變更 Wi-Fi 與帳號。" },
};
#endif /* language tables */

static const char *lookup(const muse_lang_entry_t *t, size_t n, const char *en)
{
    for (size_t i = 0; i < n; i++) {
        if (!strcmp(t[i].en, en)) {
            return t[i].text;
        }
    }
    return en;
}

const char *muse_lang_status(const char *en)
{
    return lookup(STATUS, sizeof(STATUS) / sizeof(STATUS[0]), en);
}

const char *muse_lang_message(const char *en)
{
    return lookup(MESSAGES, sizeof(MESSAGES) / sizeof(MESSAGES[0]), en);
}

const char *muse_lang_menu(const char *en)
{
    return lookup(MENU, sizeof(MENU) / sizeof(MENU[0]), en);
}

/* LVGL's Montserrat has ASCII and its symbols; fonts/muse_font_vi_<px>.c has
 * Montserrat's Vietnamese letters at the same size and baseline, and
 * fonts/muse_font_pt_<px>.c its Portuguese ones (with 16 px for the touch
 * settings pages). */
#if CONFIG_MUSE_UI_LANG_ZH_TW
/* fonts/muse_font_zhtw_20.c: Noto Sans TC's hanzi for the tables above at
 * 20 px, the menu and settings pages' size. Montserrat's other sizes, and a
 * hanzi the tables lack (a network's name), take the caption font's 16 px. */
LV_FONT_DECLARE(muse_font_zhtw_20)
LV_FONT_DECLARE(muse_font_cjk_noto_tc_16)
#endif

#if CONFIG_MUSE_CJK_FONT_NOTO_TC
LV_FONT_DECLARE(muse_font_cjk_noto_tc_16)
#if CONFIG_MUSE_ZHTW_MORE_HANZI
LV_FONT_DECLARE(muse_font_zhtw_more_16)   /* fonts/muse_font_zhtw_more_16.c: Big5's level 2 */
#endif

const lv_font_t *muse_lang_hanzi_16(void)
{
#if CONFIG_MUSE_ZHTW_MORE_HANZI
    static lv_font_t font;
    if (!font.get_glyph_dsc) {
        font = muse_font_cjk_noto_tc_16;
        font.fallback = &muse_font_zhtw_more_16;
    }
    return &font;
#else
    return &muse_font_cjk_noto_tc_16;
#endif
}
#endif

#if CONFIG_MUSE_UI_LANG_ZH_TW
const lv_font_t *muse_lang_montserrat(const lv_font_t *font)
{
    static const lv_font_t *const BASES[] = {
#if LV_FONT_MONTSERRAT_12
        &lv_font_montserrat_12,
#endif
        &lv_font_montserrat_14,
#if LV_FONT_MONTSERRAT_16
        &lv_font_montserrat_16,
#endif
        &lv_font_montserrat_20,
        &lv_font_montserrat_28,
    };
    static lv_font_t copies[sizeof(BASES) / sizeof(BASES[0])], hanzi_20;
    for (size_t i = 0; i < sizeof(BASES) / sizeof(BASES[0]); i++) {
        if (font == BASES[i]) {
            if (!copies[i].get_glyph_dsc) {
                copies[i] = *font;
                copies[i].fallback = muse_lang_hanzi_16();
                if (font == &lv_font_montserrat_20) {
                    hanzi_20 = muse_font_zhtw_20;
                    hanzi_20.fallback = muse_lang_hanzi_16();
                    copies[i].fallback = &hanzi_20;
                }
            }
            return &copies[i];
        }
    }
    return font;
}

/* Whether fonts/muse_font_zhtw_20.c has every letter of `text` above ASCII. */
static bool zhtw_20_has(const char *text)
{
    for (const unsigned char *p = (const unsigned char *)text; *p;) {
        /* UTF-8, as the tables and Muse's text are; a stray byte is a letter
         * the font lacks. */
        int more = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : -1;
        if (more < 0) {
            return false;
        }
        uint32_t c = more ? *p & (0x3F >> more) : *p;
        p++;
        for (int i = 0; i < more; i++, p++) {
            if ((*p & 0xC0) != 0x80) {
                return false;
            }
            c = (c << 6) | (*p & 0x3F);
        }
        lv_font_glyph_dsc_t g;
        if (c > 0x7E && !muse_font_zhtw_20.get_glyph_dsc(&muse_font_zhtw_20, &g, c, 0)) {
            return false;
        }
    }
    return true;
}
#else
#if CONFIG_MUSE_UI_LANG_VI
#define LANG_FONT(px) muse_font_vi_##px
#else
#define LANG_FONT(px) muse_font_pt_##px
#define LANG_FONT_16 1
#endif
#if LV_FONT_MONTSERRAT_12
LV_FONT_DECLARE(LANG_FONT(12))
#endif
LV_FONT_DECLARE(LANG_FONT(14))
#if LANG_FONT_16 && LV_FONT_MONTSERRAT_16
LV_FONT_DECLARE(LANG_FONT(16))
#endif
LV_FONT_DECLARE(LANG_FONT(20))
LV_FONT_DECLARE(LANG_FONT(28))

const lv_font_t *muse_lang_montserrat(const lv_font_t *font)
{
    static const struct {
        const lv_font_t *base, *letters;
    } SIZES[] = {
#if LV_FONT_MONTSERRAT_12
        { &lv_font_montserrat_12, &LANG_FONT(12) },
#endif
        { &lv_font_montserrat_14, &LANG_FONT(14) },
#if LANG_FONT_16 && LV_FONT_MONTSERRAT_16
        { &lv_font_montserrat_16, &LANG_FONT(16) },
#endif
        { &lv_font_montserrat_20, &LANG_FONT(20) },
        { &lv_font_montserrat_28, &LANG_FONT(28) },
    };
    static lv_font_t copies[sizeof(SIZES) / sizeof(SIZES[0])];
    for (size_t i = 0; i < sizeof(SIZES) / sizeof(SIZES[0]); i++) {
        if (font == SIZES[i].base) {
            if (!copies[i].get_glyph_dsc) {
                copies[i] = *font;
                copies[i].fallback = SIZES[i].letters;
            }
            return &copies[i];
        }
    }
    return font;
}
#endif
#else
const char *muse_lang_status(const char *en)
{
    return en;
}

const char *muse_lang_message(const char *en)
{
    return en;
}

const char *muse_lang_menu(const char *en)
{
    return en;
}

#if !CONFIG_MUSE_UI_FREEINK
const lv_font_t *muse_lang_montserrat(const lv_font_t *font)
{
    return font;
}
#endif
#endif

#if !CONFIG_MUSE_UI_FREEINK
#if CONFIG_MUSE_LATIN_FONT
LV_FONT_DECLARE(muse_font_latin_16)
#endif

#if CONFIG_MUSE_CJK_FONT_NOTO
LV_FONT_DECLARE(muse_font_cjk_noto_16)
#define LABEL_CJK_FONT muse_font_cjk_noto_16
#elif CONFIG_MUSE_CJK_FONT_NOTO_TC
LV_FONT_DECLARE(muse_font_cjk_noto_tc_16)
#define LABEL_CJK_FONT muse_font_cjk_noto_tc_16
#elif CONFIG_MUSE_CJK_FONT_24
LV_FONT_DECLARE(muse_font_cjk_24)
#define LABEL_CJK_FONT muse_font_cjk_24
#elif CONFIG_MUSE_CJK_FONT
LV_FONT_DECLARE(muse_font_cjk_16)
#define LABEL_CJK_FONT muse_font_cjk_16
#endif

const lv_font_t *muse_lang_label_font(const char *text, const lv_font_t *plain)
{
#if CONFIG_MUSE_UI_LANG_ZH_TW
    /* The screen's own text at Montserrat 20 keeps Montserrat for its ASCII,
     * with the hanzi beside it at 20 px. Text with a hanzi the tables lack
     * (a status Muse sends) is whole in the caption font, below. */
    if (plain == &lv_font_montserrat_20 && muse_text_has_cjk(text) && zhtw_20_has(text)) {
        return muse_lang_montserrat(plain);
    }
#endif
#if CONFIG_MUSE_CJK_FONT
    if (muse_text_has_cjk(text)) {
        /* The 16 px CJK fonts have no ASCII: a copy that falls back to
         * unscii-16, or with CONFIG_MUSE_LATIN_FONT to the accented font
         * (ASCII included), draws a mixed label's other letters too. The
         * 24 px font has ASCII; the fallback adds accented letters. */
        static lv_font_t cjk_fb;
        if (!cjk_fb.get_glyph_dsc) {
            cjk_fb = LABEL_CJK_FONT;
#if CONFIG_MUSE_LATIN_FONT
            cjk_fb.fallback = &muse_font_latin_16;
#else
            cjk_fb.fallback = &lv_font_unscii_16;
#endif
#if CONFIG_MUSE_ZHTW_MORE_HANZI
            static lv_font_t more;   /* Big5's level 2 next, then the other letters */
            more = muse_font_zhtw_more_16;
            more.fallback = cjk_fb.fallback;
            cjk_fb.fallback = &more;
#endif
        }
        return &cjk_fb;
    }
#endif
#if CONFIG_MUSE_LATIN_FONT
    if (muse_text_has_latin(text)) {
        return &muse_font_latin_16;
    }
#endif
    (void)text;
    return plain;
}
#endif

#if CONFIG_MUSE_UI_LANG_PT_BR
/* The letters fonts/muse_font_pt_<px>.c and the caption font have. */
static bool pt_letter(uint32_t c)
{
    static const char LETTERS[] = "ÀÁÂÃÇÉÊÍÓÔÕÚÜàáâãçéêíóôõúü";
    const unsigned char *p = (const unsigned char *)LETTERS;
    while (*p) {
        uint32_t l = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
        if (l == c) {
            return true;
        }
        p += 2;
    }
    return false;
}
#endif

const lv_font_t *muse_lang_hanzi(const lv_font_t *symbols, int px)
{
#if CONFIG_MUSE_UI_LANG_ZH_TW
    static lv_font_t copies[2];
    lv_font_t *copy = &copies[px >= 20];
    *copy = *symbols;
    copy->fallback = px >= 20 ? muse_lang_montserrat(&lv_font_montserrat_20)->fallback : muse_lang_hanzi_16();
    return copy;
#else
    (void)px;
    return symbols;
#endif
}

bool muse_lang_showable(const char *text)
{
#if CONFIG_MUSE_UI_LANG_PT_BR
    bool accented = false;
    for (const unsigned char *p = (const unsigned char *)text; *p;) {
        if (*p < 0x80) {
            p++;
        } else if ((p[0] & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80
                   && pt_letter(((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F))) {
            accented = true;
            p += 2;
        } else {
            return false;   /* anything else is folded to ASCII, as before */
        }
    }
    return accented;
#elif CONFIG_MUSE_UI_LANG_ZH_TW
    return muse_text_has_cjk(text);   /* drawn by the fallback fonts as it is */
#else
    (void)text;
    return false;
#endif
}
