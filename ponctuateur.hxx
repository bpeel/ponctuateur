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

#ifndef INCLUDED_PONCTUATEUR_H
#define INCLUDED_PONCTUATEUR_H

#include <cppuhelper/compbase2.hxx>
#include <rtl/ustring.hxx>
#include <com/sun/star/awt/XDialogEventHandler.hpp>
#include <com/sun/star/lang/XEventListener.hpp>
#include <com/sun/star/view/XSelectionChangeListener.hpp>

#include <optional>

namespace com::sun::star::container
{
class XIndexAccess;
}
namespace com::sun::star::text
{
class XTextDocument;
class XTextRange;
}
namespace com::sun::star::frame
{
class XController;
}
namespace com::sun::star::view
{
class XSelectionSupplier;
}
namespace com::sun::star::util
{
class XSearchable;
class XSearchDescriptor;
}

namespace uk::co::busydoingnothing::ponctuateur
{

typedef cppu::WeakComponentImplHelper2<css::awt::XDialogEventHandler,
                                       css::view::XSelectionChangeListener>
    PonctuateurBase;

class Ponctuateur : public PonctuateurBase
{
public:
    static css::uno::Reference<Ponctuateur>
    create(const css::uno::Reference<css::text::XTextDocument>& xTextDocument);

    css::uno::Sequence<rtl::OUString> getSupportedMethodNames() override;
    sal_Bool callHandlerMethod(const css::uno::Reference<css::awt::XDialog>& xDialog,
                               const css::uno::Any& eventObject,
                               const rtl::OUString& sMethodName) override;

    void disposing(const css::lang::EventObject& source) override;

    void selectionChanged(const css::lang::EventObject& event) override;

    void dispose() override;

    ~Ponctuateur() override;

private:
    Ponctuateur(const css::uno::Reference<css::text::XTextDocument>& xTextDocument);

    struct Replacement
    {
        css::uno::Reference<css::text::XTextRange> xRange;
        rtl::OUString sText;
    };

    osl::Mutex m_aMutex;

    css::uno::Reference<css::text::XTextDocument> m_xTextDocument;
    css::uno::Reference<css::frame::XController> m_xController;
    css::uno::Reference<css::view::XSelectionSupplier> m_xSelSupplier;
    css::uno::Reference<css::util::XSearchable> m_xSearchable;
    css::uno::Reference<css::util::XSearchDescriptor> m_xSearchDescriptor;
    css::uno::Reference<css::util::XSearchDescriptor> m_xQuoteSearchDescriptor;
    bool m_bFrenchQuotes = true;
    bool m_bNonBreakingSpaces = true;
    bool m_bTwoLevelQuotes = true;
    bool m_bNarrowSpaces = true;
    bool m_bAutoAdvance = true;
    std::optional<Replacement> m_replacement;

    void handleClose(const css::uno::Reference<css::awt::XDialog>& xDialog);
    void handleSearchAll(const css::uno::Reference<css::awt::XDialog>& xDialog);
    void handleSearchPrevious(const css::uno::Reference<css::awt::XDialog>& xDialog);
    void handleSearchNext(const css::uno::Reference<css::awt::XDialog>& xDialog);
    void handleReplace(const css::uno::Reference<css::awt::XDialog>& xDialog);
    void handleReplaceAll(const css::uno::Reference<css::awt::XDialog>& xDialog);

    struct Handler
    {
        rtl::OUString sMethodName;
        void (Ponctuateur::*pMethod)(const css::uno::Reference<css::awt::XDialog>& xDialog);
    };

    static const std::array<Handler, 6> methods;

    struct Toggle
    {
        rtl::OUString sMethodName;
        bool Ponctuateur::* pMember;
    };

    static const std::array<Toggle, 5> toggles;

    void resetReplacement();
    void doReplacement();
    css::uno::Reference<css::container::XIndexAccess> currentSelection() const;
    css::uno::Reference<css::text::XTextRange> cursorStartPos() const;
    css::uno::Reference<css::text::XTextRange> cursorEndPos() const;
    bool tryReplacement(const css::uno::Reference<css::text::XTextRange>& xRange);
    void searchNextFromPoint(const css::uno::Reference<css::text::XTextRange>& xSearchStart);
    css::uno::Reference<css::text::XTextRange>
    searchNext(const css::uno::Reference<css::text::XTextRange>& searchStart) const;
    rtl::OUString getReplacement(const css::uno::Reference<css::text::XTextRange>& xRange) const;
    inline sal_Unicode narrowSpace() const;
    inline rtl::OUString outerQuoteStart() const;
    inline rtl::OUString outerQuoteEnd() const;
    inline rtl::OUString innerQuoteStart() const;
    inline rtl::OUString innerQuoteEnd() const;
    int getQuoteLevel(const css::uno::Reference<css::text::XTextRange>& xEnd) const;
    void dropReferences();
};

}

#endif
