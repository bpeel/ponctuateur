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

#include <cppuhelper/implbase3.hxx>
#include <com/sun/star/lang/XInitialization.hpp>
#include <com/sun/star/lang/XServiceInfo.hpp>
#include <com/sun/star/task/XJob.hpp>

namespace com::sun::star::uno
{
class XComponentContext;
}

namespace uk::co::busydoingnothing::ponctuateur
{
class PonctuateurFactoryImpl
    : public cppu::WeakImplHelper3<css::task::XJob, css::lang::XServiceInfo,
                                   css::lang::XInitialization>
{
public:
    // XInitialization will be called upon createInstanceWithArguments[AndContext]()
    void SAL_CALL initialize(css::uno::Sequence<css::uno::Any> const& args) override;
    // XServiceInfo
    rtl::OUString SAL_CALL getImplementationName() override;
    sal_Bool SAL_CALL supportsService(rtl::OUString const& serviceName) override;
    css::uno::Sequence<rtl::OUString> SAL_CALL getSupportedServiceNames() override;
    // XJob
    css::uno::Any execute(const css::uno::Sequence<css::beans::NamedValue>& arguments) override;

    static rtl::OUString getImplementationNameStatic();
    static css::uno::Sequence<rtl::OUString> getSupportedServiceNamesStatic();
    static css::uno::Reference<css::uno::XInterface>
    create(const css::uno::Reference<css::uno::XComponentContext>& xContext);
};
}

#endif
