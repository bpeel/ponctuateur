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

#ifndef INCLUDED_PONCTUATEUR_QUOTE_LEVEL_CACHE_H
#define INCLUDED_PONCTUATEUR_QUOTE_LEVEL_CACHE_H

#include <cppuhelper/compbase1.hxx>
#include <com/sun/star/uno/Reference.h>
#include <com/sun/star/util/XModifyListener.hpp>

#include <vector>

namespace com::sun::star::text
{
class XText;
class XTextCursor;
class XTextDocument;
class XTextRange;
class XTextRangeCompare;
}
namespace com::sun::star::util
{
class XModifyBroadcaster;
class XSearchable;
class XSearchDescriptor;
}

namespace uk::co::busydoingnothing::ponctuateur
{

typedef cppu::WeakComponentImplHelper1<css::util::XModifyListener>
    QuoteLevelCacheBase;

class QuoteLevelCache : public QuoteLevelCacheBase
{
public:
    QuoteLevelCache(const css::uno::Reference<css::text::XTextDocument>& xTextDocument);
    int getLevel(const css::uno::Reference<css::text::XTextRange>& xPos);
    void replaceRange(const css::uno::Reference<css::text::XTextRange>& xRange,
                      const rtl::OUString& replacement);

    void SAL_CALL disposing(const css::lang::EventObject& source) override;
    void SAL_CALL dispose() override;
    void SAL_CALL modified(const css::lang::EventObject& event) override;

    ~QuoteLevelCache() override;

private:
    osl::Mutex m_aMutex;
    bool m_bConstructed;

    // Represents a range for which cachedLevel is valid. The start
    // and end are inclusive. If no range is cached then this will be
    // null.
    css::uno::Reference<css::text::XTextCursor> m_xCachedCursor;
    int m_cachedLevel;

    enum class CacheState
    {
        NONE,
        ONLY_START,
        FULL,
    };
    CacheState m_cacheState;

    // xPos is assumed to be a point range, ie, the start and end are
    // the same. The point is compared with m_xCachedRange. The return
    // value is:
    // 1: if the point is after the range
    // 0: if the point is in the range
    // -1: if the point is before the range
    int compareWithCachedRange(const css::uno::Reference<css::text::XTextRange>& xPos) const;

    void setLevelFromStart(const css::uno::Reference<css::text::XTextRange>& xStart, int level);
    bool setNextRange();
    void findRangeEnd();
    void jumpToFirstRange();

    void dropReferences();

    css::uno::Reference<css::text::XText> m_xText;
    css::uno::Reference<css::util::XSearchable> m_xSearchable;
    css::uno::Reference<css::util::XSearchDescriptor> m_xSearchDescriptor;
    css::uno::Reference<css::text::XTextRangeCompare> m_xTextRangeCompare;
    css::uno::Reference<css::util::XModifyBroadcaster> m_xModifyBroadcaster;
};

}

#endif
