#include "ponctuateur.hxx"

#include <com/sun/star/awt/XCheckBox.hpp>
#include <com/sun/star/lang/EventObject.hpp>
#include <com/sun/star/text/XText.hpp>
#include <com/sun/star/text/XTextDocument.hpp>
#include <com/sun/star/view/XSelectionSupplier.hpp>

#include <array>

using namespace rtl;

Ponctuateur::Ponctuateur(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
    : m_xTextDocument(xTextDocument)
{
    if (!m_xTextDocument.is())
        return;

    m_xController = m_xTextDocument->getCurrentController();

    if (!m_xController.is())
        return;

    m_xSelSupplier.set(m_xController, css::uno::UNO_QUERY);
}

css::uno::Reference<Ponctuateur>
Ponctuateur::create(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
{
    css::uno::Reference<Ponctuateur> xPonctuateur(new Ponctuateur(xTextDocument));

    return xPonctuateur;
}

const std::array<Ponctuateur::Handler, 6> Ponctuateur::methods = {
    Handler{ OUString("SearchAll"), &Ponctuateur::handleSearchAll },
    Handler{ OUString("SearchPrevious"), &Ponctuateur::handleSearchPrevious },
    Handler{ OUString("SearchNext"), &Ponctuateur::handleSearchNext },
    Handler{ OUString("Replace"), &Ponctuateur::handleReplace },
    Handler{ OUString("ReplaceAll"), &Ponctuateur::handleReplaceAll },
    Handler{ OUString("Close"), &Ponctuateur::handleClose },
};

const std::array<Ponctuateur::Toggle, 5> Ponctuateur::toggles = {
    Toggle{ OUString("FrenchQuotes"), &Ponctuateur::m_bFrenchQuotes },
    Toggle{ OUString("NonBreakingSpaces"), &Ponctuateur::m_bNonBreakingSpaces },
    Toggle{ OUString("TwoLevelQuotes"), &Ponctuateur::m_bTwoLevelQuotes },
    Toggle{ OUString("NarrowSpaces"), &Ponctuateur::m_bNarrowSpaces },
    Toggle{ OUString("AutoAdvance"), &Ponctuateur::m_bAutoAdvance },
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

    for (const auto& it : toggles)
    {
        if (sMethodName == it.sMethodName)
        {
            css::lang::EventObject event;

            if (!(eventObject >>= event))
                return false;

            css::uno::Reference<css::awt::XCheckBox> xCheckBoxModel(event.Source,
                                                                    css::uno::UNO_QUERY);

            if (!xCheckBoxModel.is())
                return false;

            switch (xCheckBoxModel->getState())
            {
                case 0:
                    this->*it.pMember = false;
                    break;
                case 1:
                    this->*it.pMember = true;
                    break;
            }

            return true;
        }
    }

    return false;
}
