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

#include "ponctuateurfactory.hxx"

#include <com/sun/star/uno/XComponentContext.hpp>
#include <com/sun/star/awt/DialogProvider2.hpp>
#include <com/sun/star/awt/XButton.hpp>
#include <com/sun/star/awt/XControlContainer.hpp>
#include <com/sun/star/awt/XDialog2.hpp>
#include <com/sun/star/awt/XTopWindow.hpp>
#include <com/sun/star/deployment/PackageInformationProvider.hpp>
#include <com/sun/star/lang/XMultiComponentFactory.hpp>
#include <com/sun/star/text/XTextDocument.hpp>

#include "ponctuateur.hxx"

using namespace rtl;

namespace uk::co::busydoingnothing::ponctuateur
{

PonctuateurFactory::PonctuateurFactory(
    const css::uno::Reference<css::uno::XComponentContext>& xContext)
    : m_xContext(xContext)
{
}

void SAL_CALL PonctuateurFactory::initialize(css::uno::Sequence<css::uno::Any> const& args)
{
}

css::uno::Reference<css::awt::XDialog2>
PonctuateurFactory::createDialog(const css::uno::Reference<Ponctuateur>& xPonctuateur)
{
    css::uno::Reference<css::awt::XDialog2> xDialog;

    OUString sPackageRoot = css::deployment::PackageInformationProvider::get(m_xContext)
                                ->getPackageLocation("uk.co.busydoingnothing.ponctuateur");

    OUString sDialogUrl = sPackageRoot + "/ponctuateur.xdl";

    css::uno::Reference<css::awt::XDialogProvider2> xDialogProvider
        = css::awt::DialogProvider2::create(m_xContext);

    try
    {
        xDialog.set(xDialogProvider->createDialogWithHandler(sDialogUrl, xPonctuateur),
                    css::uno::UNO_QUERY);
    }
    catch (css::uno::Exception& e)
    {
        xDialog.clear();
    }

    return xDialog;
}

void SAL_CALL
PonctuateurFactory::createPonctuateur(const css::uno::Reference<css::frame::XFrame>& xFrame)
{
    if (!xFrame.is() || !m_xContext.is())
        return;

    // Check if we already have a ponctuateur for this frame
    for (const auto& ponctuateurData : m_aPonctuateurs)
    {
        if (ponctuateurData.xFrame == xFrame)
        {
            // Just show the existing dialog instead
            css::uno::Reference<css::awt::XTopWindow> xTopWindow(ponctuateurData.xDialog,
                                                                 css::uno::UNO_QUERY);
            if (xTopWindow.is())
                xTopWindow->toFront();
            return;
        }
    }

    css::uno::Reference<css::frame::XController> xController = xFrame->getController();

    if (!xController.is())
        return;

    css::uno::Reference<css::text::XTextDocument> xTextDocument(xController->getModel(),
                                                                css::uno::UNO_QUERY);

    if (!xTextDocument.is())
        return;

    PonctuateurData data;

    data.xFrame = xFrame;
    xFrame->addEventListener(getEventListener());

    data.xTextDocument = xTextDocument;
    data.xTextDocument->addEventListener(getEventListener());

    data.xPonctuateur = Ponctuateur::create(xTextDocument);
    data.xPonctuateur->addEventListener(getEventListener());

    data.xDialog = createDialog(data.xPonctuateur);

    if (!data.xDialog.is())
        return;

    css::uno::Reference<css::lang::XComponent> xDialogComponent(data.xDialog, css::uno::UNO_QUERY);
    if (xDialogComponent.is())
        xDialogComponent->addEventListener(getEventListener());

    css::uno::Reference<css::awt::XTopWindow> xTopWindow(
        data.xDialog, css::uno::UNO_QUERY);
    if (xTopWindow.is())
        xTopWindow->addTopWindowListener(this);

    css::uno::Reference<css::awt::XControlContainer> xControlContainer(
        data.xDialog, css::uno::UNO_QUERY);
    if (xControlContainer.is())
    {
        data.xCloseButton.set(xControlContainer->getControl("close"), css::uno::UNO_QUERY);
        if (data.xCloseButton.is())
            data.xCloseButton->addActionListener(this);
    }

    m_aPonctuateurs.push_back(std::move(data));

    css::uno::Reference<css::awt::XWindow> xWindow(data.xDialog, css::uno::UNO_QUERY);
    if (xWindow.is())
        xWindow->setVisible(true);
}

rtl::OUString SAL_CALL PonctuateurFactory::getImplementationName()
{
    return getImplementationNameStatic();
}

sal_Bool SAL_CALL PonctuateurFactory::supportsService(OUString const& serviceName)
{
    return false;
}

css::uno::Sequence<OUString> SAL_CALL PonctuateurFactory::getSupportedServiceNames()
{
    return getSupportedServiceNamesStatic();
}

OUString PonctuateurFactory::getImplementationNameStatic()
{
    return OUString("uk.co.busydoingnothing.ponctuateur.PonctuateurFactory");
}

css::uno::Sequence<OUString> PonctuateurFactory::getSupportedServiceNamesStatic()
{
    css::uno::Sequence<OUString> names(0);
    return names;
}

css::uno::Reference<css::uno::XInterface>
PonctuateurFactory::create(const css::uno::Reference<css::uno::XComponentContext>& xContext)
{
    return static_cast<css::lang::XTypeProvider*>(new PonctuateurFactory(xContext));
}

void PonctuateurFactory::disposePonctuateurData(struct PonctuateurData& data)
{
    if (data.xTextDocument.is())
    {
        data.xTextDocument->removeEventListener(getEventListener());
        data.xTextDocument.clear();
    }

    if (data.xPonctuateur.is())
    {
        data.xPonctuateur->removeEventListener(getEventListener());
        data.xPonctuateur->dispose();
        data.xPonctuateur.clear();
    }

    if (data.xCloseButton.is())
    {
        data.xCloseButton->removeActionListener(this);
        data.xCloseButton.clear();
    }

    if (data.xDialog.is())
    {
        css::uno::Reference<css::awt::XTopWindow> xTopWindow(
            data.xDialog, css::uno::UNO_QUERY);
        if (xTopWindow.is())
            xTopWindow->removeTopWindowListener(this);

        css::uno::Reference<css::lang::XComponent> xDialogComponent(
            data.xDialog, css::uno::UNO_QUERY);
        if (xDialogComponent.is())
        {
            xDialogComponent->removeEventListener(getEventListener());
            xDialogComponent->dispose();
        }

        data.xDialog.clear();
    }

    if (data.xFrame.is())
    {
        data.xFrame->removeEventListener(getEventListener());
        data.xFrame.clear();
    }
}

void PonctuateurFactory::disposing(const css::lang::EventObject &source)
{
    for (auto it = m_aPonctuateurs.begin(); it != m_aPonctuateurs.end(); ++it)
    {
        if (source.Source == it->xTextDocument
            || source.Source == it->xPonctuateur
            || source.Source == it->xDialog
            || source.Source == it->xFrame
            || source.Source == it->xCloseButton)
        {
            PonctuateurData& toRemovePos = *it;
            PonctuateurData toRemove = std::move(toRemovePos);

            if (++it != m_aPonctuateurs.end())
                toRemovePos = std::move(m_aPonctuateurs.back());

            m_aPonctuateurs.pop_back();

            disposePonctuateurData(toRemove);

            break;
        }
    }
}

void SAL_CALL PonctuateurFactory::windowOpened(const css::lang::EventObject& e)
{
}

void SAL_CALL PonctuateurFactory::windowClosing(const css::lang::EventObject& e)
{
    for (const auto& ponctuateurData : m_aPonctuateurs)
    {
        if (ponctuateurData.xDialog == e.Source)
        {
            css::uno::Reference<css::lang::XComponent> xDialogComponent(
                ponctuateurData.xDialog, css::uno::UNO_QUERY);
            if (xDialogComponent.is())
                xDialogComponent->dispose();
            break;
        }
    }
}

void SAL_CALL PonctuateurFactory::windowClosed(const css::lang::EventObject& e)
{
}

void SAL_CALL PonctuateurFactory::windowMinimized(const css::lang::EventObject& e)
{
}

void SAL_CALL PonctuateurFactory::windowNormalized(const css::lang::EventObject& e)
{
}

void SAL_CALL PonctuateurFactory::windowActivated(const css::lang::EventObject& e)
{
}

void SAL_CALL PonctuateurFactory::windowDeactivated(const css::lang::EventObject& e)
{
}

void SAL_CALL PonctuateurFactory::actionPerformed(const css::awt::ActionEvent& e)
{
    for (const auto& ponctuateurData : m_aPonctuateurs)
    {
        if (ponctuateurData.xCloseButton == e.Source)
        {
            css::uno::Reference<css::lang::XComponent> xDialogComponent(
                ponctuateurData.xDialog, css::uno::UNO_QUERY);
            if (xDialogComponent.is())
                xDialogComponent->dispose();
            break;
        }
    }
}

PonctuateurFactory::~PonctuateurFactory()
{
    std::vector<PonctuateurData> aPonctuateurs;

    // Move the list into a tempory buffer so that we won’t get into a
    // mess if anything tries to remove itself while we’re disposing
    // the whole list.
    m_aPonctuateurs.swap(aPonctuateurs);

    for (auto& data : aPonctuateurs)
        disposePonctuateurData(data);
}

}
