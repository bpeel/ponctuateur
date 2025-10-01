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
#include <unistd.h>
#include <vector>
#include <osl/file.hxx>

#include <sal/config.h>

#include <cppuhelper/bootstrap.hxx>
#include <rtl/bootstrap.hxx>
#include <rtl/ustrbuf.hxx>
#include <osl/file.hxx>
#include <com/sun/star/awt/DialogProvider2.hpp>
#include <com/sun/star/bridge/UnoUrlResolver.hpp>
#include <com/sun/star/bridge/XUnoUrlResolver.hpp>
#include <com/sun/star/lang/XMultiComponentFactory.hpp>
#include <com/sun/star/uno/Reference.hxx>
#include <com/sun/star/frame/theDesktop.hpp>
#include <com/sun/star/text/XTextDocument.hpp>

#include "ponctuateur.hxx"

using namespace rtl;

namespace
{
OUString fileUrlFromUtf8(const char* s)
{
    OUString path = OUString::fromUtf8(OString(s, strlen(s))), url;

    if (osl::FileBase::getFileURLFromSystemPath(path, url) != osl::FileBase::E_None)
        return OUString();

    return url;
}

OUString getDialogUrl()
{
    std::vector<char> cwd(4);
    const char* cwd_path;

    while ((cwd_path = getcwd(cwd.data(), cwd.capacity())) == NULL
           && errno == ERANGE)
        cwd.reserve(cwd.capacity() * 2);

    OUString url = fileUrlFromUtf8(cwd_path);

    if (url.isEmpty())
        return url;
    else
        return url + "/ponctuateur.xdl";
}

css::uno::Reference<css::uno::XComponentContext> connectToDebugInstance()
{
    if (const char* oo_sdk = getenv("OO_SDK_URE_LIB_DIR"))
    {
        OUString url = fileUrlFromUtf8(oo_sdk);

        if (!url.isEmpty())
            Bootstrap::set(OUString("URE_BOOTSTRAP"), url + "/fundamentalrc");
    }

    // create default local component context
    css::uno::Reference<css::uno::XComponentContext> xLocalContext(
        cppu::defaultBootstrap_InitialComponentContext());
    if (!xLocalContext.is())
        throw cppu::BootstrapException(OUString("no local component context!"));

    // create a URL resolver
    css::uno::Reference<css::bridge::XUnoUrlResolver> xUrlResolver(
        css::bridge::UnoUrlResolver::create(xLocalContext));

    OUStringBuffer sConnectString;
    sConnectString.append("uno:pipe,name=")
        .appendAscii(getlogin())
        .append(";urp;StarOffice.ComponentContext");

    // try to connect to office
    try
    {
        return css::uno::Reference<css::uno::XComponentContext>(
            xUrlResolver->resolve(sConnectString.makeStringAndClear()), css::uno::UNO_QUERY_THROW);
    }
    catch (const css::uno::Exception&)
    {
        throw cppu::BootstrapException(OUString("connection failed"));
    }
}
}

int main()
{
    css::uno::Reference<css::uno::XComponentContext> xContext;

    try
    {
        xContext = connectToDebugInstance();
    }
    catch (cppu::BootstrapException& e)
    {
        std::cerr << "Error connecting to LibreOffice: " << e.getMessage() << std::endl;
        return 1;
    }

    css::uno::Reference<css::lang::XMultiComponentFactory> xMCF = xContext->getServiceManager();

    css::uno::Reference<css::frame::XDesktop2> xDesktop = css::frame::theDesktop::get(xContext);

    css::uno::Reference<css::frame::XFrame> xFrame(xDesktop->getCurrentFrame(),
                                                   css::uno::UNO_QUERY);

    if (!xFrame.is())
    {
        std::cerr << "no current frame" << std::endl;
        return 1;
    }

    css::uno::Reference<css::frame::XController> xController = xFrame->getController();

    css::uno::Reference<css::text::XTextDocument> xTextDocument(xController->getModel(),
                                                                css::uno::UNO_QUERY);

    if (!xTextDocument.is())
    {
        std::cerr << "couldn’t get text document" << std::endl;
        return 1;
    }

    OUString sDialogUrl = getDialogUrl();
    if (sDialogUrl.isEmpty())
    {
        std::cerr << "error getting dialog URL" << std::endl;
        return 1;
    }

    css::uno::Reference<Ponctuateur> xPonctuateur = Ponctuateur::create(xTextDocument);

    css::uno::Reference<css::awt::XDialogProvider2> xDialogProvider
        = css::awt::DialogProvider2::create(xContext);
    css::uno::Reference<css::awt::XDialog> xDialog;

    try
    {
        xDialog.set(xDialogProvider->createDialogWithHandler(sDialogUrl, xPonctuateur));
    }
    catch (css::uno::Exception& e)
    {
        std::cerr << "error: " << e.Message << std::endl;
        return 1;
    }

    xDialog->execute();

    return 0;
}
