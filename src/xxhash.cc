/* Copyright (c) 2026 VillageSQL Contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <https://www.gnu.org/licenses/>.
 */

#include <villagesql/vsql.h>

#include <cstdint>
#include <string>
#include "xxhash.h"

using namespace vsql;
// util methods
int32_t to_signed32(uint32_t hash) {
  if (hash <= INT32_MAX) {
    return static_cast<int32_t>(hash);
  }
  return static_cast<int32_t>(
    static_cast<int64_t>(hash) - (1LL << 32)
  );
}

int64_t to_signed64(uint64_t hash) {
  if (hash <= INT64_MAX) {
    return static_cast<int64_t>(hash);
  }
  return -1 - static_cast<int64_t>(UINT64_MAX - hash);
}

std::string to_hex(const XXH128_canonical_t& canonical) {
  const char* hex = "0123456789abcdef";
  std::string result;
  result.reserve(32);

  for (auto byte : canonical.digest) {
    result += hex[byte >> 4];
    result += hex[byte & 0x0F];
  }

  return result;
}

// Main methods
void xxh32_impl(StringArg input, IntResult out) {
  if (input.is_null()) {
    out.set_null();
    return;
  }
  auto str = input.value();
  uint32_t hash = XXH32(str.data(), str.length(), 0);
  out.set(to_signed32(hash));
}

void xxh64_impl(StringArg input, IntResult out) {
  if (input.is_null()) {
    out.set_null();
    return;
  }
  auto str = input.value();
  uint64_t hash = XXH64(str.data(), str.length(), 0);
  out.set(to_signed64(hash));
}

void xxh128_hex_impl(StringArg input, StringResult out) {
  if (input.is_null()) {
    out.set_null();
    return;
  }
  auto str = input.value();

  XXH128_hash_t hash = XXH3_128bits(str.data(), str.length());
  XXH128_canonical_t canonical;
  XXH128_canonicalFromHash(&canonical, hash);
  out.set(to_hex(canonical));
}

VEF_GENERATE_ENTRY_POINTS(
    make_extension()
        .func(
            make_func<&xxh32_impl>("xxh32").param(STRING).returns(INT).deterministic().build())
        .func(
            make_func<&xxh64_impl>("xxh64").param(STRING).returns(INT).deterministic().build())
        .func(
            make_func<&xxh128_hex_impl>("xxh128_hex").param(STRING).returns(STRING).deterministic().build())

)
