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

#include "ponctuateur.hxx"

#include <com/sun/star/awt/XCheckBox.hpp>
#include <com/sun/star/lang/EventObject.hpp>
#include <com/sun/star/container/XIndexAccess.hpp>
#include <com/sun/star/text/XText.hpp>
#include <com/sun/star/text/XTextDocument.hpp>
#include <com/sun/star/text/XTextRange.hpp>
#include <com/sun/star/text/XTextRangeCompare.hpp>
#include <com/sun/star/util/XSearchable.hpp>
#include <com/sun/star/util/XSearchDescriptor.hpp>
#include <com/sun/star/view/XSelectionSupplier.hpp>

#include <array>

using namespace rtl;

namespace
{
constexpr sal_Unicode CHAR_NARROW_SPACE = u'\u202f';
constexpr sal_Unicode CHAR_NON_BREAKING_SPACE = u'\u00a0';
constexpr sal_Unicode CHAR_FRENCH_QUOTE_START = u'\u00ab';
constexpr sal_Unicode CHAR_FRENCH_QUOTE_END = u'\u00bb';
constexpr sal_Unicode CHAR_ENGLISH_QUOTE_START = u'\u201c';
constexpr sal_Unicode CHAR_ENGLISH_QUOTE_END = u'\u201d';
}

namespace uk::co::busydoingnothing::ponctuateur
{

Ponctuateur::Ponctuateur(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
    : PonctuateurBase(m_aMutex)
    , m_xTextDocument(xTextDocument)
{
    if (!m_xTextDocument.is())
        return;

    m_xTextDocument->addEventListener(this);

    m_xController = m_xTextDocument->getCurrentController();

    if (!m_xController.is())
        return;

    m_xController->addEventListener(this);

    m_xSelSupplier.set(m_xController, css::uno::UNO_QUERY);

    if (!m_xSelSupplier.is())
        return;

    m_xSelSupplier->addSelectionChangeListener(this);

    m_xSearchable.set(m_xTextDocument, css::uno::UNO_QUERY);

    if (!m_xSearchable.is())
        return;

    m_xSearchDescriptor = m_xSearchable->createSearchDescriptor();

    if (!m_xSearchDescriptor.is())
        return;

    static const char16_t searchString[] = u"\\s*\"\\s*|["
                                           "\u00ab" // «
                                           "\u201c" // “
                                           "]\\s*|\\s*["
                                           "\u00bb" // »
                                           "\u201d" // ”
                                           "?:;!]";

    m_xSearchDescriptor->setSearchString(OUString(
        reinterpret_cast<const sal_Unicode*>(&searchString[0]), std::size(searchString) - 1));
    m_xSearchDescriptor->setPropertyValue("SearchRegularExpression", css::uno::Any(true));

    m_xQuoteSearchDescriptor = m_xSearchable->createSearchDescriptor();

    if (m_xQuoteSearchDescriptor.is())
    {
        static const char16_t quoteSearchString[] = u"["
                                                    "\u00ab" // «
                                                    "\u201c" // “
                                                    "\u00bb" // »
                                                    "\u201d" // ”
                                                    "\""
                                                    "]";

        m_xQuoteSearchDescriptor->setSearchString(
            OUString(reinterpret_cast<const sal_Unicode*>(&quoteSearchString[0]),
                     std::size(quoteSearchString) - 1));
        m_xQuoteSearchDescriptor->setPropertyValue("SearchRegularExpression", css::uno::Any(true));
    }
}

css::uno::Reference<Ponctuateur>
Ponctuateur::create(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
{
    css::uno::Reference<Ponctuateur> xPonctuateur(new Ponctuateur(xTextDocument));

    return xPonctuateur;
}

const std::array<Ponctuateur::Handler, 6> Ponctuateur::methods = {
    Handler{ OUString("SearchAll"), &Ponctuateur::handleSearchAll },
    Handler{ OUString("SearchPrevious"), &Ponctuateur::handleSearchPrevious },
    Handler{ OUString("SearchNext"), &Ponctuateur::handleSearchNext },
    Handler{ OUString("Replace"), &Ponctuateur::handleReplace },
    Handler{ OUString("ReplaceAll"), &Ponctuateur::handleReplaceAll },
    Handler{ OUString("Close"), &Ponctuateur::handleClose },
};

const std::array<Ponctuateur::Toggle, 5> Ponctuateur::toggles = {
    Toggle{ OUString("FrenchQuotes"), &Ponctuateur::m_bFrenchQuotes },
    Toggle{ OUString("NonBreakingSpaces"), &Ponctuateur::m_bNonBreakingSpaces },
    Toggle{ OUString("TwoLevelQuotes"), &Ponctuateur::m_bTwoLevelQuotes },
    Toggle{ OUString("NarrowSpaces"), &Ponctuateur::m_bNarrowSpaces },
    Toggle{ OUString("AutoAdvance"), &Ponctuateur::m_bAutoAdvance },
};

void Ponctuateur::handleSearchAll(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    if (!m_xTextDocument.is())
        return;

    css::uno::Reference<css::text::XText> xText = m_xTextDocument->getText();

    if (!xText.is())
        return;

    searchNextFromPoint(xText->getStart());
}

void Ponctuateur::handleSearchPrevious(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    css::uno::Reference<css::text::XTextRange> xCursorStart = cursorStartPos();

    if (!xCursorStart.is() || !m_xSearchable.is() || !m_xTextDocument.is())
    {
        resetReplacement();
        return;
    }

    css::uno::Reference<css::text::XTextRangeCompare> xCompare(m_xTextDocument->getText(),
                                                               css::uno::UNO_QUERY);

    if (!xCompare.is())
    {
        resetReplacement();
        return;
    }

    css::uno::Reference<css::text::XTextRange> xLastFoundRange;

    css::uno::Reference<css::container::XIndexAccess> xIndexAccess
        = m_xSearchable->findAll(m_xSearchDescriptor);

    for (sal_Int32 i = 0, count = xIndexAccess->getCount(); i < count; i++)
    {
        css::uno::Any any = xIndexAccess->getByIndex(i);
        css::uno::Reference<css::text::XTextRange> xRange;
        if (!(any >>= xRange))
            continue;

        if (xCompare->compareRegionStarts(xRange, xCursorStart) <= 0)
            break;

        if (tryReplacement(xRange))
            xLastFoundRange = xRange;
    }

    if (!xLastFoundRange.is())
        resetReplacement();
}

void Ponctuateur::handleSearchNext(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    css::uno::Reference<css::text::XTextRange> xSearchStart = cursorEndPos();

    if (!xSearchStart.is())
    {
        resetReplacement();
        return;
    }

    searchNextFromPoint(xSearchStart);
}

void Ponctuateur::handleReplace(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    if (!m_replacement)
        return;

    doReplacement();

    if (m_bAutoAdvance)
        handleSearchNext(xDialog);
    else
        resetReplacement();
}

void Ponctuateur::handleReplaceAll(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    while (m_replacement)
    {
        doReplacement();
        handleSearchNext(xDialog);
    }
}

void Ponctuateur::handleClose(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    xDialog->endExecute();
}

css::uno::Sequence<OUString> Ponctuateur::getSupportedMethodNames()
{
    css::uno::Sequence<OUString> aSeq(std::size(methods));

    for (std::size_t i = 0; i < std::size(methods); i++)
        aSeq[i] = methods[i].sMethodName;

    return aSeq;
}

sal_Bool Ponctuateur::callHandlerMethod(const css::uno::Reference<css::awt::XDialog>& xDialog,
                                        const css::uno::Any& eventObject,
                                        const OUString& sMethodName)
{
    for (const auto& it : methods)
    {
        if (sMethodName == it.sMethodName)
        {
            (this->*it.pMethod)(xDialog);
            return true;
        }
    }

    for (const auto& it : toggles)
    {
        if (sMethodName == it.sMethodName)
        {
            css::lang::EventObject event;

            if (!(eventObject >>= event))
                return false;

            css::uno::Reference<css::awt::XCheckBox> xCheckBoxModel(event.Source,
                                                                    css::uno::UNO_QUERY);

            if (!xCheckBoxModel.is())
                return false;

            switch (xCheckBoxModel->getState())
            {
                case 0:
                    this->*it.pMember = false;
                    break;
                case 1:
                    this->*it.pMember = true;
                    break;
                default:
                    return true;
            }

            resetReplacement();

            return true;
        }
    }

    return false;
}

void Ponctuateur::resetReplacement()
{
    m_replacement.reset();
}

void Ponctuateur::doReplacement()
{
    assert(m_replacement);

    m_replacement->xRange->setString(m_replacement->sText);
}

css::uno::Reference<css::container::XIndexAccess> Ponctuateur::currentSelection() const
{
    css::uno::Reference<css::container::XIndexAccess> xIndexAccess;

    if (!m_xSearchDescriptor.is())
        return xIndexAccess;

    css::uno::Any any = m_xSelSupplier->getSelection();

    if (!(any >>= xIndexAccess))
        xIndexAccess.clear();

    return xIndexAccess;
}

css::uno::Reference<css::text::XTextRange> Ponctuateur::cursorStartPos() const
{
    css::uno::Reference<css::text::XTextRange> xRange;

    css::uno::Reference<css::container::XIndexAccess> xIndexAccess = currentSelection();

    if (!xIndexAccess.is())
        return xRange;

    sal_Int32 nIndexCount = xIndexAccess->getCount();

    if (nIndexCount <= 0)
        return xRange;

    css::uno::Any any = xIndexAccess->getByIndex(0);

    css::uno::Reference<css::text::XTextRange> xFirstSelection;
    if (!(any >>= xFirstSelection))
        return xRange;

    return xFirstSelection->getStart();
}

css::uno::Reference<css::text::XTextRange> Ponctuateur::cursorEndPos() const
{
    css::uno::Reference<css::text::XTextRange> xRange;

    css::uno::Reference<css::container::XIndexAccess> xIndexAccess = currentSelection();

    if (!xIndexAccess.is())
        return xRange;

    sal_Int32 nIndexCount = xIndexAccess->getCount();

    if (nIndexCount <= 0)
        return xRange;

    css::uno::Any any = xIndexAccess->getByIndex(nIndexCount - 1);

    css::uno::Reference<css::text::XTextRange> xLastSelection;
    if (!(any >>= xLastSelection))
        return xRange;

    return xLastSelection->getEnd();
}

bool Ponctuateur::tryReplacement(const css::uno::Reference<css::text::XTextRange>& xRange)
{
    OUString sReplacement = getReplacement(xRange);

    if (sReplacement == xRange->getString())
        return false;

    m_xSelSupplier->select(css::uno::Any(xRange));

    m_replacement = Replacement {
        xRange,
        sReplacement
    };

    return true;
}

void
Ponctuateur::searchNextFromPoint(const css::uno::Reference<css::text::XTextRange>& xSearchStart)
{
    css::uno::Reference<css::text::XTextRange> xPos(xSearchStart);

    while (true)
    {
        css::uno::Reference<css::text::XTextRange> xRange = searchNext(xPos);

        if (!xRange.is())
        {
            resetReplacement();
            break;
        }

        if (tryReplacement(xRange))
            break;

        xPos = xRange->getEnd();
    }
}

css::uno::Reference<css::text::XTextRange>
Ponctuateur::searchNext(const css::uno::Reference<css::text::XTextRange>& searchStart) const
{
    if (!m_xSearchable.is())
        return css::uno::Reference<css::text::XTextRange>();

    css::uno::Reference<css::uno::XInterface> xNextPos
        = m_xSearchable->findNext(searchStart, m_xSearchDescriptor);
    return css::uno::Reference<css::text::XTextRange>(xNextPos, css::uno::UNO_QUERY);
}

inline sal_Unicode Ponctuateur::narrowSpace() const
{
    return m_bNarrowSpaces ? CHAR_NARROW_SPACE : CHAR_NON_BREAKING_SPACE;
}

inline OUString Ponctuateur::outerQuoteStart() const
{
    return OUString(CHAR_FRENCH_QUOTE_START) + OUString(narrowSpace());
}

inline OUString Ponctuateur::outerQuoteEnd() const
{
    return OUString(narrowSpace()) + OUString(CHAR_FRENCH_QUOTE_END);
}

inline OUString Ponctuateur::innerQuoteStart() const
{
    return m_bTwoLevelQuotes ? OUString(CHAR_ENGLISH_QUOTE_START) : outerQuoteStart();
}

inline OUString Ponctuateur::innerQuoteEnd() const
{
    return m_bTwoLevelQuotes ? OUString(CHAR_ENGLISH_QUOTE_END) : outerQuoteEnd();
}

int Ponctuateur::getQuoteLevel(const css::uno::Reference<css::text::XTextRange>& xEnd) const
{
    if (!m_xTextDocument.is() || !m_xSearchable.is() || !m_xQuoteSearchDescriptor.is())
        return 0;

    css::uno::Reference<css::text::XTextRangeCompare> xCompare(m_xTextDocument->getText(),
                                                               css::uno::UNO_QUERY);

    if (!xCompare.is())
        return 0;

    css::uno::Reference<css::container::XIndexAccess> xIndexAcces
        = m_xSearchable->findAll(m_xQuoteSearchDescriptor);

    int level = 0;

    for (sal_Int32 i = 0, count = xIndexAcces->getCount(); i < count; i++)
    {
        css::uno::Any any = xIndexAcces->getByIndex(i);
        css::uno::Reference<css::text::XTextRange> xRange;
        if (!(any >>= xRange))
            continue;

        if (xCompare->compareRegionStarts(xRange, xEnd) <= 0)
            break;

        OUString sText = xRange->getString();

        if (sText.getLength() != 1)
            continue;

        switch (sText[0])
        {
            case CHAR_ENGLISH_QUOTE_START:
            case CHAR_FRENCH_QUOTE_START:
                level++;
                break;
            case CHAR_ENGLISH_QUOTE_END:
            case CHAR_FRENCH_QUOTE_END:
                level--;
                break;
            case '"':
                if (level > 0)
                    level--;
                else
                    level++;
        }
    }

    return level;
}

OUString Ponctuateur::getReplacement(const css::uno::Reference<css::text::XTextRange>& xRange) const
{
    OUString sOriginal = xRange->getString();

    for (sal_Int32 i = 0; i < sOriginal.getLength(); i++)
    {
        switch (sOriginal[i])
        {
            case u'"':
                if (m_bFrenchQuotes)
                {
                    sal_Int32 nLevel = getQuoteLevel(xRange);

                    if (nLevel > 1)
                        return innerQuoteEnd() + sOriginal.copy(i + 1);
                    else if (nLevel > 0)
                        return outerQuoteEnd() + sOriginal.copy(i + 1);
                    else
                        return sOriginal.copy(0, i) + outerQuoteStart();
                }
                else
                    return sOriginal;
            case CHAR_ENGLISH_QUOTE_START:
            case CHAR_FRENCH_QUOTE_START:
                if (m_bFrenchQuotes)
                {
                    if (m_bTwoLevelQuotes && getQuoteLevel(xRange) > 0)
                        return innerQuoteStart();
                    else
                        return outerQuoteStart();
                }
                else
                    return sOriginal;
            case CHAR_ENGLISH_QUOTE_END:
            case CHAR_FRENCH_QUOTE_END:
                if (m_bFrenchQuotes)
                {
                    if (m_bTwoLevelQuotes && getQuoteLevel(xRange) > 1)
                        return innerQuoteEnd();
                    else
                        return outerQuoteEnd();
                }
                else
                    return sOriginal;
            case '!':
            case '?':
            case ';':
                if (m_bNonBreakingSpaces)
                    return OUString(narrowSpace()) + OUString(sOriginal[i]);
                else
                    return sOriginal;
            case ':':
                if (m_bNonBreakingSpaces)
                    return OUString(CHAR_NON_BREAKING_SPACE) + OUString(':');
                else
                    return sOriginal;
        }
    }

    return sOriginal;
}

void Ponctuateur::dropReferences()
{
    if (m_xTextDocument.is())
    {
        m_xTextDocument->removeEventListener(this);
        m_xTextDocument.clear();
    }

    if (m_xController.is())
    {
        m_xController->removeEventListener(this);
        m_xController.clear();
    }

    if (m_xSelSupplier.is())
    {
        m_xSelSupplier->removeSelectionChangeListener(this);
        m_xSelSupplier.clear();
    }

    m_xSearchable.clear();
    m_xSearchDescriptor.clear();
    m_xQuoteSearchDescriptor.clear();

    m_replacement.reset();
}

void Ponctuateur::disposing(const css::lang::EventObject& source)
{
    dropReferences();
}

void Ponctuateur::selectionChanged(const css::lang::EventObject& event)
{
    resetReplacement();
}

void Ponctuateur::dispose()
{
    PonctuateurBase::dispose();
    dropReferences();
}

Ponctuateur::~Ponctuateur()
{
    dropReferences();
}

}
