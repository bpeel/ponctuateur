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

#include <cppuhelper/factory.hxx>
#include <uno/lbnames.h>
#include <com/sun/star/lang/XMultiServiceFactory.hpp>

extern "C"
{
SAL_DLLPUBLIC_EXPORT void* SAL_CALL component_getFactory(const char* pImplName,
                                                         void* pServiceManager, void* pRegistryKey)
{
    if (!pServiceManager || !pImplName)
        return 0;

    css::uno::Reference<css::uno::XInterface> xFactory;
    css::uno::Reference<css::lang::XMultiServiceFactory> xSMGR(
        reinterpret_cast<css::lang::XMultiServiceFactory*>(pServiceManager), css::uno::UNO_QUERY);
    ::rtl::OUString sImplName = ::rtl::OUString::createFromAscii(pImplName);

    if (!xFactory.is())
        return 0;

    xFactory->acquire();
    return xFactory.get();
}

SAL_DLLPUBLIC_EXPORT void SAL_CALL
component_getImplementationEnvironment(char const** ppEnvTypeName, uno_Environment**)
{
    *ppEnvTypeName = CPPU_CURRENT_LANGUAGE_BINDING_NAME;
}

} // extern C
