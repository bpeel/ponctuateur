#include <iostream>

#include <sal/config.h>

#include <cppuhelper/bootstrap.hxx>
#include <rtl/bootstrap.hxx>
#include <com/sun/star/uno/Reference.hxx>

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

    return 0;
}
