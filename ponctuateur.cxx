#include "ponctuateur.hxx"

using namespace rtl;

css::uno::Sequence<OUString> Ponctuateur::getSupportedMethodNames()
{
    return css::uno::Sequence<OUString>();
}

sal_Bool Ponctuateur::callHandlerMethod(const css::uno::Reference<css::awt::XDialog>& xDialog,
                                        const css::uno::Any& eventObject,
                                        const OUString& sMethodName)
{
    return false;
}
