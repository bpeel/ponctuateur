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
