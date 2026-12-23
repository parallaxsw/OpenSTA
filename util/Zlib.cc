// OpenSTA, Static Timing Analyzer
// Copyright (c) 2026, Parallax Software, Inc.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
//
// The origin of this software must not be misrepresented; you must not
// claim that you wrote the original software.
//
// Altered source versions must be plainly marked as such, and must not be
// misrepresented as being the original software.
//
// This notice may not be removed or altered from any source distribution.

#include "Zlib.hh"

#include <cerrno>
#include <cstring>
#include <string>

#include "Error.hh"

namespace sta {

void
closeOutputFile(gzFile &stream,
                [[maybe_unused]] std::string_view filename)
{
#ifdef ZLIB_FOUND
  // Save the write error before gzclose invalidates the message.
  // A failed write can still be followed by a successful close.
  int write_status;
  const char *message = gzerror(stream, &write_status);
  std::string write_error;
  if (write_status != Z_OK) {
    std::string_view reason(message);
    const std::string prefix = std::string(filename) + ": ";
    if (reason.starts_with(prefix))
      reason.remove_prefix(prefix.size());
    write_error = reason;
  }

  const int close_status = gzclose(stream);
  const int close_errno = errno;
  stream = nullptr;
  if (write_status != Z_OK)
    throw FileNotWritable(filename, write_error);
  if (close_status == Z_ERRNO)
    throw FileNotWritable(filename, std::strerror(close_errno));
  if (close_status != Z_OK)
    throw FileNotWritable(filename, zError(close_status));
#else
  gzclose(stream);
  stream = nullptr;
#endif
}

} // namespace sta
