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

#include "quotelevelcache.hxx"

#include <com/sun/star/text/XTextDocument.hpp>
#include <com/sun/star/text/XTextRange.hpp>
#include <com/sun/star/text/XTextRangeCompare.hpp>
#include <com/sun/star/util/XModifyBroadcaster.hpp>
#include <com/sun/star/util/XSearchable.hpp>
#include <com/sun/star/util/XSearchDescriptor.hpp>

#include "specialchars.hxx"

using namespace rtl;

namespace uk::co::busydoingnothing::ponctuateur
{

QuoteLevelCache::QuoteLevelCache(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
    : QuoteLevelCacheBase(m_aMutex)
    , m_bConstructed(false)
    , m_cacheState(CacheState::NONE)
    , m_xSearchable(xTextDocument, css::uno::UNO_QUERY)
{
    if (!m_xSearchable.is())
        return;

    m_xModifyBroadcaster.set(xTextDocument, css::uno::UNO_QUERY);
    if (!m_xModifyBroadcaster.is())
        return;
    m_xModifyBroadcaster->addModifyListener(this);

    m_xText.set(xTextDocument->getText());

    if (!m_xText.is())
        return;

    m_xCachedCursor.set(m_xText->createTextCursor());

    if (!m_xCachedCursor.is())
        return;

    m_xTextRangeCompare.set(m_xText, css::uno::UNO_QUERY);

    if (!m_xTextRangeCompare.is())
        return;

    m_xSearchDescriptor = m_xSearchable->createSearchDescriptor();

    if (!m_xSearchDescriptor.is())
        return;

    static const char16_t searchString[] = u"["
        "\u00ab" // «
        "\u201c" // “
        "\u00bb" // »
        "\u201d" // ”
        "\""
        "]";

    m_xSearchDescriptor->setSearchString(
        OUString(reinterpret_cast<const sal_Unicode*>(&searchString[0]),
                 std::size(searchString) - 1));
    m_xSearchDescriptor->setPropertyValue("SearchRegularExpression", css::uno::Any(true));

    m_bConstructed = true;
}

int QuoteLevelCache::compareWithCachedRange(
    const css::uno::Reference<css::text::XTextRange>& xPos) const
{
    const css::uno::Reference<css::text::XTextRange> xCachedRange(
        m_xCachedCursor, css::uno::UNO_QUERY_THROW);
    int comparison = m_xTextRangeCompare->compareRegionEnds(xPos, xCachedRange);

    if (comparison < -1)
        return 1;
    else if (comparison == 0)
        return 0;

    comparison = m_xTextRangeCompare->compareRegionStarts(xPos, xCachedRange);

    return comparison <= 0 ? 0 : -1;
}

void QuoteLevelCache::findRangeEnd()
{
    css::uno::Reference<css::text::XTextRange> xSearchPos(
        m_xSearchable->findNext(m_xCachedCursor, m_xSearchDescriptor), css::uno::UNO_QUERY);

    if (xSearchPos.is())
    {
        m_xCachedCursor->gotoRange(xSearchPos->getStart(), true);
    }
    else
    {
        // Set the cached range from xStart to the end of the document
        m_xCachedCursor->gotoEnd(true);
    }
}

void QuoteLevelCache::jumpToFirstRange()
{
    m_xCachedCursor->gotoRange(m_xText->getStart(), false);
    findRangeEnd();
    m_cachedLevel = 0;
}

int QuoteLevelCache::getLevel(const css::uno::Reference<css::text::XTextRange>& xPos)
{
    if (!m_bConstructed)
        return 0;

    bool restarted = false;

    css::uno::Reference<css::text::XTextRange> xCachedRange(
        m_xCachedCursor, css::uno::UNO_QUERY_THROW);

    switch (m_cacheState)
    {
        case CacheState::NONE:
            jumpToFirstRange();
            restarted = true;
            break;
        case CacheState::ONLY_START:
            {
                int comparison = m_xTextRangeCompare->compareRegionStarts(xPos, xCachedRange);

                if (comparison > 0)
                {
                    jumpToFirstRange();
                    restarted = true;
                }
                else if (comparison == 0)
                    return m_cachedLevel;
                else
                    findRangeEnd();
            }
            break;
        case CacheState::FULL:
            break;
    }

    while (true)
    {
        int comparison = m_xTextRangeCompare->compareRegionEnds(xPos, xCachedRange);

        if (comparison < 0)
        {
            // The point is after the cached range so try the next one
            if (!setNextRange())
            {
                // This means we’ve hit a point outside of the document? Something has gone wrong.
                return 0;
            }
        }
        else if (comparison == 0)
        {
            m_cacheState = CacheState::FULL;
            return m_cachedLevel;
        }
        else
        {
            comparison = m_xTextRangeCompare->compareRegionStarts(xPos, xCachedRange);

            if (comparison <= 0)
            {
                m_cacheState = CacheState::FULL;
                return m_cachedLevel;
            }
            else if (restarted)
            {
                // Something has gone wrong and we’re probably stuck in a loop
                return 0;
            }
            else
            {
                // The point is before the cached range, so start from the beginning
                jumpToFirstRange();
                restarted = true;
            }
        }
    }
}

bool QuoteLevelCache::setNextRange()
{
    // If the range is already at end of the document then it was the last one
    if (m_xTextRangeCompare->compareRegionEnds(&*m_xCachedCursor, &*m_xText) <= 0)
        return false;

    // Otherwise the character after the range should be the one that
    // matched the regular expression
    m_xCachedCursor->collapseToEnd();
    m_xCachedCursor->goRight(1, true);

    OUString sText = m_xCachedCursor->getString();

    if (sText.getLength() != 1)
    {
        // Something has gone wrong
        return false;
    }

    switch (sText[0])
    {
        case CHAR_ENGLISH_QUOTE_START:
        case CHAR_FRENCH_QUOTE_START:
            m_cachedLevel++;
            break;
        case CHAR_ENGLISH_QUOTE_END:
        case CHAR_FRENCH_QUOTE_END:
            m_cachedLevel--;
            break;
        case '"':
            if (m_cachedLevel > 0)
                m_cachedLevel--;
            else
                m_cachedLevel++;
            break;
        default:
            // Something has gone wrong
            return false;
    }

    m_xCachedCursor->collapseToEnd();
    findRangeEnd();

    return true;
}

void QuoteLevelCache::dropReferences()
{
    m_xCachedCursor.clear();
    m_xSearchDescriptor.clear();
    m_xSearchable.clear();
    m_xTextRangeCompare.clear();
    m_xText.clear();

    if (m_xModifyBroadcaster.is())
    {
        m_xModifyBroadcaster->removeModifyListener(this);
        m_xModifyBroadcaster.clear();
    }

    m_bConstructed = false;
}

void QuoteLevelCache::dispose()
{
    QuoteLevelCacheBase::dispose();
    dropReferences();
}

void QuoteLevelCache::disposing(const css::lang::EventObject& source)
{
    dropReferences();
}

void QuoteLevelCache::modified(const css::lang::EventObject& event)
{
    m_cacheState = CacheState::NONE;
}

void QuoteLevelCache::replaceRange(const css::uno::Reference<css::text::XTextRange>& xRange,
                                   const OUString& replacement)
{
    if (!m_bConstructed)
    {
        xRange->setString(replacement);
        return;
    }

    switch (m_cacheState)
    {
        case CacheState::NONE:
            xRange->setString(replacement);
            break;

        case CacheState::FULL:
            m_xCachedCursor->collapseToStart();
            [[fallthrough]];
        case CacheState::ONLY_START:
            {
                int comparison = m_xTextRangeCompare->compareRegionStarts(
                    &*m_xCachedCursor, xRange);
                // This will also set m_cacheState to NONE
                xRange->setString(replacement);
                if (comparison == 0)
                {
                    // The replacement will probably have moved our
                    // cached cursor to the end of the replacement
                    // range so we need to put it back to the
                    // beginning.
                    m_xCachedCursor->gotoRange(xRange, false);
                    m_xCachedCursor->collapseToStart();
                    m_cacheState = CacheState::ONLY_START;
                }
                else if (comparison > 0)
                {
                    // If the cached range is before the replacement
                    // range then we can just preserve the start
                    m_cacheState = CacheState::ONLY_START;
                }
            }
            break;
    }
}

QuoteLevelCache::~QuoteLevelCache()
{
    dropReferences();
}

}
