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
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Replies spoken by OpenAI's text-to-speech (CONFIG_MUSE_TTS_OPENAI): a
 * muse_tts.h provider. Muse still answers in text; each reply message goes to
 * POST /v1/audio/speech and the MP3 that comes back is played through the
 * session's decoder and speaker, the captions following it.
 *
 * The API key is not in the firmware. It is sent once over the console and
 * kept in NVS (namespace "muse_tts"):
 *
 *     >tts.key=sk-...     store it ("@tts ok"); an empty value erases it
 *     >tts                "@tts key <length> ..." or "@tts no key"
 *
 * Without a key the provider declines, and replies are shown in silence as
 * without a provider. NVS here is plaintext: use a key made for this gadget,
 * with a spending limit.
 */

/* Registers the provider. Call once, before the Muse session starts. */
void muse_tts_openai_init(void);

/* A reply may be coming (the talk key went down): connects to the service
 * now, on the provider's task, so the reply's speech starts sooner. */
void muse_tts_openai_warm(void);

/* The reply's text so far, as it arrives. Once its first sentence is whole,
 * that sentence's speech is asked for at once; the provider's start() then
 * adopts it when the session speaks the message. One try a turn. */
void muse_tts_openai_ahead(const char *text);

/* The console words above. True if `line` was one of them. */
bool muse_tts_openai_console(const char *line);

#ifdef __cplusplus
}
#endif
