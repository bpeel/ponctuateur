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

#include <iostream>
#include <span>
#include <string>
#include <array>
#include <assert.h>

#include <cppuhelper/implbase1.hxx>
#include <cppuhelper/bootstrap.hxx>
#include <rtl/bootstrap.hxx>
#include <com/sun/star/awt/XCheckBox.hpp>
#include <com/sun/star/frame/theDesktop.hpp>
#include <com/sun/star/text/XTextDocument.hpp>
#include <com/sun/star/text/XTextRangeCompare.hpp>
#include <com/sun/star/view/XSelectionSupplier.hpp>

#include "quotelevelcache.hxx"
#include "ponctuateur.hxx"

using namespace rtl;
using namespace uk::co::busydoingnothing::ponctuateur;

namespace com::sun::star::awt
{
class XItemListener;
}

namespace
{
class FakeCheckBox : public cppu::WeakImplHelper1<css::awt::XCheckBox>
{
public:
    FakeCheckBox(bool value)
        : value(value)
    {
    }
    void SAL_CALL addItemListener(const css::uno::Reference<css::awt::XItemListener>& l) override {}
    void SAL_CALL removeItemListener(const css::uno::Reference<css::awt::XItemListener>& l) override
    {
    }
    short SAL_CALL getState() override { return value; }
    void SAL_CALL setState(sal_Int16 n) override {}
    void SAL_CALL setLabel(const OUString& label) override {}
    void SAL_CALL enableTriState(sal_Bool b) override {}

private:
    bool value;
};

css::uno::Reference<css::lang::XComponent>
openTextDocument(const css::uno::Reference<css::uno::XComponentContext>& xContext)
{
    css::uno::Reference<css::frame::XDesktop2> xDesktop = css::frame::theDesktop::get(xContext);

    return xDesktop->loadComponentFromURL(
        "private:factory/swriter", "_blank", 0, css::uno::Sequence<css::beans::PropertyValue>());
}

OUString literalToString(const char16_t *textLiteral)
{
    return OUString(reinterpret_cast<const sal_Unicode*>(textLiteral),
                    std::char_traits<char16_t>::length(textLiteral));
 }

void testTextLevels(const css::uno::Reference<css::text::XTextDocument>& xTextDocument,
                    const char16_t *textLiteral,
                    const std::span<int>& levels)
{
    OUString text = literalToString(textLiteral);
    css::uno::Reference<css::text::XText> xText = xTextDocument->getText();
    css::uno::Reference<css::text::XTextRangeCompare> xCompare(xText, css::uno::UNO_QUERY_THROW);

    xText->setString(text);

    css::uno::Reference<css::view::XSelectionSupplier> xSelSupplier(
        xTextDocument->getCurrentController(), css::uno::UNO_QUERY_THROW);
    css::uno::Reference<css::text::XTextCursor> xCursor
        = xText->createTextCursor();
    css::uno::Reference<css::text::XTextRange> xCursorRange(xCursor, css::uno::UNO_QUERY_THROW);
    xCursor->gotoStart(false);

    css::uno::Reference<QuoteLevelCache> quoteLevelCache = new QuoteLevelCache(xTextDocument);

    for (auto it = levels.begin(); it != levels.end(); ++it)
    {
        if (it != levels.begin())
            assert(xCursor->goRight(1, false));

        assert(quoteLevelCache->getLevel(xCursorRange) == *it);
    }

    assert(xCompare->compareRegionEnds(xCursorRange, xText->getEnd()) == 0);

    for (auto it = levels.rbegin(); it != levels.rend(); ++it)
    {
        assert(quoteLevelCache->getLevel(xCursorRange) == *it);
        if (it + 1 != levels.rend())
            assert(xCursor->goLeft(1, false));
    }
}

void testOnlyStartCache(const css::uno::Reference<css::text::XTextDocument> xTextDocument,
                        int pos,
                        int expectedLevel)
{
    css::uno::Reference<css::text::XText> xText = xTextDocument->getText();
    css::uno::Reference<css::text::XTextCursor> xCursor
        = xText->createTextCursor();

    xText->setString(literalToString(u"before «inside» after"));

    // Get the level inside the quotes so that the cached range will
    // be the entire “inside” string
    css::uno::Reference<QuoteLevelCache> quoteLevelCache = new QuoteLevelCache(xTextDocument);

    xCursor->gotoStart(false);
    assert(xCursor->goRight(11, false));

    assert(quoteLevelCache->getLevel(&*xCursor) == 1);

    // Modify the text so that the cached range will only contain the start
    assert(xCursor->goRight(1, true));
    quoteLevelCache->replaceRange(&*xCursor, OUString("o"));

    xCursor->gotoStart(false);
    assert(xCursor->goRight(pos, false));

    assert(quoteLevelCache->getLevel(&*xCursor) == expectedLevel);
}

void testQuoteLevelCache(const css::uno::Reference<css::text::XTextDocument> xTextDocument)
{
    std::array<int, 16> expectedValues = { 0, 1, 1, 0, 0, 1, 1, 2, 2, 3, 3, 2, 2, 1, 1, 0 };

    testTextLevels(xTextDocument, u"\"1\" «1«2«3»2»1»", expectedValues);

    // Test a point before the cached range
    testOnlyStartCache(xTextDocument, 0, 0);
    // Test at the cached point
    testOnlyStartCache(xTextDocument, 8, 1);
    // Test after the cached point
    testOnlyStartCache(xTextDocument, 17, 0);
}

void setToggle(const css::uno::Reference<Ponctuateur>& xPonctuateur,
               const char16_t *toggleName,
               bool value)
{
    css::uno::Reference<FakeCheckBox> xCheckBox = new FakeCheckBox(value);
    css::lang::EventObject event = { xCheckBox };
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(event), literalToString(toggleName));
}

void testReplaceAll(const css::uno::Reference<css::text::XTextDocument>& xTextDocument,
                    const css::uno::Reference<Ponctuateur>& xPonctuateur,
                    const char16_t *sourceLiteral,
                    const char16_t *expectedLiteral)
{
    OUString source = literalToString(sourceLiteral);
    OUString expected = literalToString(expectedLiteral);

    css::uno::Reference<css::text::XText> xText = xTextDocument->getText();

    xText->setString(source);
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchAll");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "ReplaceAll");

    OUString actual = xText->getString();

    if (actual != expected)
    {
        std::cerr << "testReplaceAll results do not match" << std::endl
                  << " Expected \"" << expected << "\"" << std::endl
                  << " Actual   \"" << actual << "\"" << std::endl;
    }

    assert(actual == expected);
}

void testReplacementOptions(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
{
    css::uno::Reference<Ponctuateur> xPonctuateur = Ponctuateur::create(xTextDocument);

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"Level 0 «Level 1 «Level 2 «Level 3»»» What! Is this? It’s this: One; two",
                   u"Level 0 « Level 1 “Level 2 “Level 3”” » What ! "
                   "Is this ? It’s this : One ; two");

    setToggle(xPonctuateur, u"FrenchQuotes", false);

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"Level 0 «Level 1 «Level 2 «Level 3»»» \"english\" What! "
                   "Is this? It’s this: One; two",
                   u"Level 0 «Level 1 «Level 2 «Level 3»»» \"english\" What ! "
                   "Is this ? It’s this : One ; two");

    setToggle(xPonctuateur, u"FrenchQuotes", true);
    setToggle(xPonctuateur, u"NonBreakingSpaces", false);

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"Level 0 «Level 1 «Level 2 «Level 3»»» What! Is this? It’s this: One; two",
                   u"Level 0 « Level 1 “Level 2 “Level 3”” » What! "
                   "Is this? It’s this: One; two");

    setToggle(xPonctuateur, u"TwoLevelQuotes", false);

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"Level 0 «Level 1 «Level 2 «Level 3»»»",
                   u"Level 0 « Level 1 « Level 2 « Level 3 » » »");

    setToggle(xPonctuateur, u"NonBreakingSpaces", true);
    setToggle(xPonctuateur, u"TwoLevelQuotes", true);
    setToggle(xPonctuateur, u"NarrowSpaces", false);

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"Level 0 «Level 1 «Level 2»» What! Is this? It’s this: One; two",
                   u"Level 0 « Level 1 “Level 2” » What ! Is this ? It’s this : One ; two");

    xPonctuateur->dispose();
}

void testDirectionlessQuotes(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
{
    css::uno::Reference<Ponctuateur> xPonctuateur = Ponctuateur::create(xTextDocument);

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"\"What is your favourite colour?\" asked the wizard. "
                   "\"Blue. No yel– Auuuuuuuugh!\" replied Galahad.",
                   u"« What is your favourite colour ? » asked the wizard. "
                   "« Blue. No yel– Auuuuuuuugh ! » replied Galahad.");

    testReplaceAll(xTextDocument,
                   xPonctuateur,
                   u"«Nested «directionless quotes\" don’t really work.\"",
                   u"« Nested “directionless quotes” don’t really work. »");

    xPonctuateur->dispose();
}

void testReplaceBackwards(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
{
    css::uno::Reference<css::text::XText> xText = xTextDocument->getText();
    css::uno::Reference<Ponctuateur> xPonctuateur = Ponctuateur::create(xTextDocument);
    css::uno::Reference<css::view::XSelectionSupplier> xSelSupplier(
        xTextDocument->getCurrentController(), css::uno::UNO_QUERY_THROW);

    xText->setString(literalToString(u"!What! «Can» this?"));

    css::uno::Reference<css::text::XTextCursor> xCursor = xText->createTextCursor();
    xCursor->gotoEnd(false);
    xSelSupplier->select(css::uno::Any(xCursor));

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchPrevious");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u"!What! «Can» this ?"));

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchPrevious");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u"!What! «Can » this ?"));

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchPrevious");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u"!What! « Can » this ?"));

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchPrevious");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u"!What ! « Can » this ?"));

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchPrevious");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u" !What ! « Can » this ?"));

    xPonctuateur->dispose();
}

void testNoAdvance(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
{
    css::uno::Reference<css::text::XText> xText = xTextDocument->getText();
    css::uno::Reference<Ponctuateur> xPonctuateur = Ponctuateur::create(xTextDocument);
    css::uno::Reference<css::view::XSelectionSupplier> xSelSupplier(
        xTextDocument->getCurrentController(), css::uno::UNO_QUERY_THROW);
    css::uno::Reference<css::text::XTextRangeCompare> xCompare(xText, css::uno::UNO_QUERY_THROW);

    xText->setString(literalToString(u"Hey, “what” there"));

    setToggle(xPonctuateur, u"AutoAdvance", false);

    css::uno::Reference<css::text::XTextCursor> xCursor = xText->createTextCursor();
    xCursor->gotoStart(false);
    xSelSupplier->select(css::uno::Any(xCursor));

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchNext");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u"Hey, « what” there"));

    xCursor->gotoStart(false);
    assert(xCursor->goRight(7, false));

    css::uno::Reference<css::container::XIndexAccess> xIndexAccess;
    assert(xSelSupplier->getSelection() >>= xIndexAccess);
    assert(xIndexAccess->getCount() == 1);
    css::uno::Reference<css::text::XTextRange> xSelectionRange;
    assert(xIndexAccess->getByIndex(0) >>= xSelectionRange);

    assert(xCompare->compareRegionStarts(&*xCursor, xSelectionRange) == 0);
    assert(xCompare->compareRegionEnds(&*xCursor, xSelectionRange) == 0);

    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "SearchNext");
    xPonctuateur->callHandlerMethod(nullptr, css::uno::Any(), "Replace");

    assert(xText->getString() == literalToString(u"Hey, « what » there"));

    xPonctuateur->dispose();
}

}

int main()
{
    css::uno::Reference<css::uno::XComponentContext> xContext;

    try
    {
        xContext = cppu::bootstrap();
    }
    catch (cppu::BootstrapException& e)
    {
        std::cerr << "Error connecting to LibreOffice: " << e.getMessage() << std::endl;
        return 1;
    }

    css::uno::Reference<css::text::XTextDocument> xTextDocument(
        openTextDocument(xContext), css::uno::UNO_QUERY_THROW);

    testQuoteLevelCache(xTextDocument);
    testReplacementOptions(xTextDocument);
    testDirectionlessQuotes(xTextDocument);
    testReplaceBackwards(xTextDocument);
    testNoAdvance(xTextDocument);

    xTextDocument->dispose();

    return 0;
}
