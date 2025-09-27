#include <cppuhelper/implbase1.hxx>
#include <rtl/ustring.hxx>
#include <com/sun/star/awt/XDialogEventHandler.hpp>

class Ponctuateur : public cppu::WeakImplHelper1<css::awt::XDialogEventHandler>
{
public:
    css::uno::Sequence<rtl::OUString> getSupportedMethodNames() override;
    sal_Bool callHandlerMethod(const css::uno::Reference<css::awt::XDialog>& xDialog,
                               const css::uno::Any& eventObject,
                               const rtl::OUString& sMethodName) override;
};
