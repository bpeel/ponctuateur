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
#include <assert.h>

#include <cppuhelper/bootstrap.hxx>
#include <rtl/bootstrap.hxx>
#include <com/sun/star/frame/theDesktop.hpp>
#include <com/sun/star/text/XTextDocument.hpp>
#include <com/sun/star/text/XTextRangeCompare.hpp>
#include <com/sun/star/view/XSelectionSupplier.hpp>

#include "quotelevelcache.hxx"

using namespace rtl;
using namespace uk::co::busydoingnothing::ponctuateur;

namespace
{
css::uno::Reference<css::lang::XComponent>
openTextDocument(const css::uno::Reference<css::uno::XComponentContext>& xContext)
{
    css::uno::Reference<css::frame::XDesktop2> xDesktop = css::frame::theDesktop::get(xContext);

    return xDesktop->loadComponentFromURL(
        "private:factory/swriter", "_blank", 0, css::uno::Sequence<css::beans::PropertyValue>());
}

void testTextLevels(const css::uno::Reference<css::text::XTextDocument>& xTextDocument,
                    const char16_t *textLiteral,
                    const std::span<int>& levels)
{
    OUString text(reinterpret_cast<const sal_Unicode*>(textLiteral),
                  std::char_traits<char16_t>::length(textLiteral));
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

    xTextDocument->dispose();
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

    std::array<int, 16> expectedValues = { 0, 1, 1, 0, 0, 1, 1, 2, 2, 3, 3, 2, 2, 1, 1, 0 };

    testTextLevels(xTextDocument, u"\"1\" «1«2«3»2»1»", expectedValues);

    return 0;
}
