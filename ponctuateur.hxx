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

private:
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
};
