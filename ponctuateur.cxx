#include "ponctuateur.hxx"

#include <com/sun/star/awt/XCheckBox.hpp>
#include <com/sun/star/lang/EventObject.hpp>
#include <com/sun/star/container/XIndexAccess.hpp>
#include <com/sun/star/text/XText.hpp>
#include <com/sun/star/text/XTextDocument.hpp>
#include <com/sun/star/text/XTextRange.hpp>
#include <com/sun/star/util/XSearchable.hpp>
#include <com/sun/star/util/XSearchDescriptor.hpp>
#include <com/sun/star/view/XSelectionSupplier.hpp>

#include <array>

using namespace rtl;

namespace
{
constexpr sal_Unicode CHAR_NARROW_SPACE = u'\u202f';
constexpr sal_Unicode CHAR_NON_BREAKING_SPACE = u'\u00a0';
constexpr sal_Unicode CHAR_FRENCH_QUOTE_START = u'\u00ab';
constexpr sal_Unicode CHAR_FRENCH_QUOTE_END = u'\u00bb';
constexpr sal_Unicode CHAR_ENGLISH_QUOTE_START = u'\u201c';
constexpr sal_Unicode CHAR_ENGLISH_QUOTE_END = u'\u201d';
}

Ponctuateur::Ponctuateur(const css::uno::Reference<css::text::XTextDocument>& xTextDocument)
    : m_xTextDocument(xTextDocument)
{
    if (!m_xTextDocument.is())
        return;

    m_xTextDocument->addEventListener(this);

    m_xController = m_xTextDocument->getCurrentController();

    if (!m_xController.is())
        return;

    m_xController->addEventListener(this);

    m_xSelSupplier.set(m_xController, css::uno::UNO_QUERY);

    if (!m_xSelSupplier.is())
        return;

    m_xSelSupplier->addSelectionChangeListener(this);

    m_xSearchable.set(m_xTextDocument, css::uno::UNO_QUERY);

    if (!m_xSearchable.is())
        return;

    m_xSearchDescriptor = m_xSearchable->createSearchDescriptor();

    if (!m_xSearchDescriptor.is())
        return;

    static const char16_t searchString[] = u"\\s*["
                                           "\u00ab" // «
                                           "\u201c" // “
                                           "\"]\\s*|\\s*["
                                           "\u00bb" // »
                                           "\u201d" // ”
                                           "\"?:;!]";

    m_xSearchDescriptor->setSearchString(OUString(
        reinterpret_cast<const sal_Unicode*>(&searchString[0]), std::size(searchString) - 1));
    m_xSearchDescriptor->setPropertyValue("SearchRegularExpression", css::uno::Any(true));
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
    if (!m_xTextDocument.is())
        return;

    css::uno::Reference<css::text::XText> xText = m_xTextDocument->getText();

    if (!xText.is())
        return;

    searchNextFromPoint(xText->getStart());
}

void Ponctuateur::handleSearchPrevious(const css::uno::Reference<css::awt::XDialog>& xDialog) {}

void Ponctuateur::handleSearchNext(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    css::uno::Reference<css::text::XTextRange> xSearchStart = cursorEndPos();

    if (!xSearchStart.is())
    {
        resetReplacement();
        return;
    }

    searchNextFromPoint(xSearchStart);
}

void Ponctuateur::handleReplace(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    if (!m_replacement)
        return;

    doReplacement();

    if (m_bAutoAdvance)
        handleSearchNext(xDialog);
    else
        resetReplacement();
}

void Ponctuateur::handleReplaceAll(const css::uno::Reference<css::awt::XDialog>& xDialog)
{
    while (m_replacement)
    {
        doReplacement();
        handleSearchNext(xDialog);
    }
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
                default:
                    return true;
            }

            resetReplacement();

            return true;
        }
    }

    return false;
}

void Ponctuateur::resetReplacement()
{
    m_replacement.reset();
}

void Ponctuateur::doReplacement()
{
    assert(m_replacement);

    m_replacement->xRange->setString(m_replacement->sText);
}

css::uno::Reference<css::text::XTextRange> Ponctuateur::cursorEndPos() const
{
    css::uno::Reference<css::text::XTextRange> xRange;

    if (!m_xSearchDescriptor.is())
        return xRange;

    css::uno::Any any = m_xSelSupplier->getSelection();
    css::uno::Reference<css::container::XIndexAccess> xIndexAccess;
    if (!(any >>= xIndexAccess))
        return xRange;

    sal_Int32 nIndexCount = xIndexAccess->getCount();

    if (nIndexCount <= 0)
        return xRange;

    any = xIndexAccess->getByIndex(nIndexCount - 1);

    css::uno::Reference<css::text::XTextRange> xLastSelection;
    if (!(any >>= xLastSelection))
        return xRange;

    return xLastSelection->getEnd();
}

void
Ponctuateur::searchNextFromPoint(const css::uno::Reference<css::text::XTextRange>& xSearchStart)
{
    css::uno::Reference<css::text::XTextRange> xPos(xSearchStart);

    while (true)
    {
        css::uno::Reference<css::text::XTextRange> xRange = searchNext(xPos);

        if (!xRange.is())
        {
            resetReplacement();
            break;
        }

        OUString sOriginal = xRange->getString();
        OUString sReplacement = getReplacement(sOriginal);

        if (sReplacement == sOriginal)
        {
            xPos = xRange->getEnd();
            continue;
        }

        m_xSelSupplier->select(css::uno::Any(xRange));

        m_replacement = Replacement {
            xRange,
            sReplacement
        };

        break;
    }
}

css::uno::Reference<css::text::XTextRange>
Ponctuateur::searchNext(const css::uno::Reference<css::text::XTextRange>& searchStart) const
{
    if (!m_xSearchable.is())
        return css::uno::Reference<css::text::XTextRange>();

    css::uno::Reference<css::uno::XInterface> xNextPos
        = m_xSearchable->findNext(searchStart, m_xSearchDescriptor);
    return css::uno::Reference<css::text::XTextRange>(xNextPos, css::uno::UNO_QUERY);
}

inline sal_Unicode Ponctuateur::narrowSpace() const
{
    return m_bNarrowSpaces ? CHAR_NARROW_SPACE : CHAR_NON_BREAKING_SPACE;
}

OUString Ponctuateur::getReplacement(const OUString& s) const
{
    for (sal_Int32 i = 0; i < s.getLength(); i++)
    {
        switch (s[i])
        {
            case u'"':
            case CHAR_ENGLISH_QUOTE_START:
            case CHAR_FRENCH_QUOTE_START:
                return OUString(CHAR_FRENCH_QUOTE_START) + OUString(narrowSpace());
            case CHAR_ENGLISH_QUOTE_END:
            case CHAR_FRENCH_QUOTE_END:
                return OUString(narrowSpace()) + OUString(CHAR_FRENCH_QUOTE_END);
            case '!':
            case '?':
            case ';':
                return OUString(narrowSpace()) + OUString(s[i]);
            case ':':
                return OUString(CHAR_NON_BREAKING_SPACE) + OUString(s[i]);
        }
    }

    return s;
}

void Ponctuateur::dropReferences()
{
    if (m_xTextDocument.is())
    {
        m_xTextDocument->removeEventListener(this);
        m_xTextDocument.clear();
    }

    if (m_xController.is())
    {
        m_xController->removeEventListener(this);
        m_xController.clear();
    }

    if (m_xSelSupplier.is())
    {
        m_xSelSupplier->removeSelectionChangeListener(this);
        m_xSelSupplier.clear();
    }

    m_xSearchable.clear();
    m_xSearchDescriptor.clear();
}

void Ponctuateur::disposing(const css::lang::EventObject& source)
{
    dropReferences();
}

void Ponctuateur::selectionChanged(const css::lang::EventObject& event)
{
    resetReplacement();
}

Ponctuateur::~Ponctuateur()
{
    dropReferences();
}
