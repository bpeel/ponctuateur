#include "ponctuateur.hxx"

#include <array>

using namespace rtl;

const std::array<Ponctuateur::Handler, 6> Ponctuateur::methods = {
    Handler{ OUString("SearchAll"), &Ponctuateur::handleSearchAll },
    Handler{ OUString("SearchPrevious"), &Ponctuateur::handleSearchPrevious },
    Handler{ OUString("SearchNext"), &Ponctuateur::handleSearchNext },
    Handler{ OUString("Replace"), &Ponctuateur::handleReplace },
    Handler{ OUString("ReplaceAll"), &Ponctuateur::handleReplaceAll },
    Handler{ OUString("Close"), &Ponctuateur::handleClose },
};

void Ponctuateur::handleSearchAll(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
}

void Ponctuateur::handleSearchPrevious(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
}

void Ponctuateur::handleSearchNext(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
}

void Ponctuateur::handleReplace(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
}

void Ponctuateur::handleReplaceAll(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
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

    return false;
}
