# Copyright (c) Meta Platforms, Inc. and affiliates.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# CONFIG_MUSE_CHARM_LOOK: the default avatar with its glow in the look's colours.
#
# The renderer (avatar/muse_pixel.c) is the file an avatar's author starts from
# and the avatar tools build on its own, so it stays as it is. This writes the
# build a copy of it, `out`, whose mode colours go through muse_look_rgb()
# (muse_look.h) on their way into the palette. A renderer that no longer has
# those lines is copied as it is, with a warning: Muse then keeps its colours.
function(muse_look_avatar in out)
    file(READ "${in}" text)
    set(n 0)
    foreach(pair
            "#include \"muse_pixel.h\"\n|#include \"muse_pixel.h\"\n#include \"muse_look.h\"\n"
            "hex_rgb(target->f[i])|hex_rgb(muse_look_rgb(target->f[i]))"
            "hex_rgb(target->acc)|hex_rgb(muse_look_rgb(target->acc))")
        string(FIND "${pair}" "|" bar)
        string(SUBSTRING "${pair}" 0 ${bar} was)
        math(EXPR after "${bar} + 1")
        string(SUBSTRING "${pair}" ${after} -1 now)
        string(FIND "${text}" "${was}" at)
        if(NOT at EQUAL -1)
            string(REPLACE "${was}" "${now}" text "${text}")
            math(EXPR n "${n} + 1")
        endif()
    endforeach()
    if(NOT n EQUAL 3)
        message(WARNING "The Charm look found ${n} of the 3 lines it changes in ${in}: Muse keeps its own colours.")
        file(READ "${in}" text)
    endif()
    set(old "")
    if(EXISTS "${out}")
        file(READ "${out}" old)
    endif()
    if(NOT old STREQUAL text)
        file(WRITE "${out}" "${text}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${in}")
endfunction()
