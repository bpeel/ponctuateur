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

#include "protocolhandler.hxx"

#include <com/sun/star/uno/XComponentContext.hpp>

#include <iostream>

using namespace rtl;

namespace uk::co::busydoingnothing::ponctuateur
{

void SAL_CALL ProtocolHandler::initialize(css::uno::Sequence<css::uno::Any> const& args)
{
}

css::uno::Sequence<css::uno::Reference<css::frame::XDispatch>>
    SAL_CALL ProtocolHandler::queryDispatches(
        const css::uno::Sequence<css::frame::DispatchDescriptor>& aRequests)
{
    sal_Int32 length = aRequests.getLength();
    css::uno::Sequence<css::uno::Reference<css::frame::XDispatch>> seq(length);

    for (sal_Int32 i = 0; i < length; i++)
    {
        seq[i] = queryDispatch(aRequests[i].FeatureURL, aRequests[i].FrameName,
                               aRequests[i].SearchFlags);
    }

    return seq;
}

css::uno::Reference<css::frame::XDispatch> SAL_CALL ProtocolHandler::queryDispatch(
    const css::util::URL& url, const rtl::OUString& sTargetFrameName, sal_Int32 nSearchFlags)
{
    std::cout << "ProtocolHandler called for " << url.Complete << " with frame name " << sTargetFrameName << std::endl;
    return css::uno::Reference<css::frame::XDispatch>();
}

rtl::OUString SAL_CALL ProtocolHandler::getImplementationName()
{
    return getImplementationNameStatic();
}

sal_Bool SAL_CALL ProtocolHandler::supportsService(OUString const& serviceName)
{
    css::uno::Sequence<OUString> names = getSupportedServiceNames();

    for (sal_Int32 i = 0, count = names.getLength(); i < count; i++)
        if (names[i] == serviceName)
            return true;

    return false;
}

css::uno::Sequence<OUString> SAL_CALL ProtocolHandler::getSupportedServiceNames()
{
    return getSupportedServiceNamesStatic();
}

OUString ProtocolHandler::getImplementationNameStatic()
{
    return OUString("uk.co.busydoingnothing.ponctuateur.ProtocolHandler");
}

css::uno::Sequence<OUString> ProtocolHandler::getSupportedServiceNamesStatic()
{
    css::uno::Sequence<OUString> names(1);
    names[0] = OUString("com.sun.star.frame.ProtocolHandler");
    return names;
}

css::uno::Reference<css::uno::XInterface>
ProtocolHandler::create(const css::uno::Reference<css::uno::XComponentContext>& xContext)
{
    return static_cast<css::lang::XTypeProvider*>(new ProtocolHandler());
}

}
