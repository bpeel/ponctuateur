// Ponctuateur – A LibreOffice extension to automate French ponctuation
// Copyright (C) 2025  Neil Roberts
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.

#ifndef INCLUDED_PONCTUATEUR_SPECIAL_CHARS_H
#define INCLUDED_PONCTUATEUR_SPECIAL_CHARS_H

#include <sal/types.h>

namespace uk::co::busydoingnothing::ponctuateur
{
constexpr sal_Unicode CHAR_NARROW_SPACE = u'\u202f';
constexpr sal_Unicode CHAR_NON_BREAKING_SPACE = u'\u00a0';
constexpr sal_Unicode CHAR_FRENCH_QUOTE_START = u'\u00ab';
constexpr sal_Unicode CHAR_FRENCH_QUOTE_END = u'\u00bb';
constexpr sal_Unicode CHAR_ENGLISH_QUOTE_START = u'\u201c';
constexpr sal_Unicode CHAR_ENGLISH_QUOTE_END = u'\u201d';
}

#endif
