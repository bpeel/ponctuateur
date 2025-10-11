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

#ifndef INCLUDED_PONCTUATEUR_FACTORY_H
#define INCLUDED_PONCTUATEUR_FACTORY_H

#include <cppuhelper/implbase5.hxx>
#include <com/sun/star/awt/XActionListener.hpp>
#include <com/sun/star/awt/XTopWindowListener.hpp>
#include <com/sun/star/lang/XInitialization.hpp>
#include <com/sun/star/lang/XServiceInfo.hpp>
#include <uk/co/busydoingnothing/ponctuateur/XPonctuateurFactory.hpp>

#include <vector>

namespace com::sun::star::uno
{
class XComponentContext;
}
namespace com::sun::star::awt
{
class XButton;
class XDialog2;
}
namespace com::sun::star::text
{
class XTextDocument;
}

namespace uk::co::busydoingnothing::ponctuateur
{
class Ponctuateur;

class PonctuateurFactory
    : public cppu::WeakImplHelper5<XPonctuateurFactory, css::lang::XServiceInfo,
                                   css::lang::XInitialization, css::awt::XTopWindowListener,
                                   css::awt::XActionListener>
{
public:
    // XInitialization will be called upon createInstanceWithArguments[AndContext]()
    void SAL_CALL initialize(css::uno::Sequence<css::uno::Any> const& args) override;
    // XServiceInfo
    rtl::OUString SAL_CALL getImplementationName() override;
    sal_Bool SAL_CALL supportsService(rtl::OUString const& serviceName) override;
    css::uno::Sequence<rtl::OUString> SAL_CALL getSupportedServiceNames() override;
    // XPonctuateurFactory
    void SAL_CALL createPonctuateur(const css::uno::Reference<css::frame::XFrame>& xFrame) override;
    // XEventListener
    void disposing(const css::lang::EventObject &source) override;
    // XTopWindowListener
    void SAL_CALL windowOpened(const css::lang::EventObject& e) override;
    void SAL_CALL windowClosing(const css::lang::EventObject& e) override;
    void SAL_CALL windowClosed(const css::lang::EventObject& e) override;
    void SAL_CALL windowMinimized(const css::lang::EventObject& e) override;
    void SAL_CALL windowNormalized(const css::lang::EventObject& e) override;
    void SAL_CALL windowActivated(const css::lang::EventObject& e) override;
    void SAL_CALL windowDeactivated(const css::lang::EventObject& e) override;
    // XActionListener
    void SAL_CALL actionPerformed(const css::awt::ActionEvent& e) override;

    static rtl::OUString getImplementationNameStatic();
    static css::uno::Sequence<rtl::OUString> getSupportedServiceNamesStatic();
    static css::uno::Reference<css::uno::XInterface>
    create(const css::uno::Reference<css::uno::XComponentContext>& xContext);

    ~PonctuateurFactory() override;

private:
    struct PonctuateurData
    {
        css::uno::Reference<css::text::XTextDocument> xTextDocument;
        css::uno::Reference<Ponctuateur> xPonctuateur;
        css::uno::Reference<css::awt::XDialog2> xDialog;
        css::uno::Reference<css::frame::XFrame> xFrame;
        css::uno::Reference<css::awt::XButton> xCloseButton;
    };

    std::vector<PonctuateurData> m_aPonctuateurs;

    css::uno::Reference<css::uno::XComponentContext> m_xContext;

    PonctuateurFactory(const css::uno::Reference<css::uno::XComponentContext>& xContext);

    css::uno::Reference<css::awt::XDialog2>
    createDialog(const css::uno::Reference<Ponctuateur>& xPonctuateur);

    void disposePonctuateurData(struct PonctuateurData& data);

    // This class has two XEventListener bases so this helper function
    // is meant to help always pick the same one
    css::lang::XEventListener* getEventListener() { return static_cast<XTopWindowListener*>(this); }
};
}

#endif
