/// \file
/// \brief Implementación de la comprobación de JSON y XML.

#include "datacheck.h"

#include "syntaxtoken.h"
#include "xmlmarkup.h"

#include <QCoreApplication>
#include <QList>
#include <QRegularExpression>
#include <QXmlStreamReader>

namespace mdcheck {

namespace {

QString message(const char *text)
{
    return QCoreApplication::translate("MainWindow", text);
}

int lineOf(const QString &text, qsizetype position)
{
    return int(QStringView(text).left(position).count(QLatin1Char('\n'))) + 1;
}

// Recorre el JSON con una pila propia: sin recursión, un anidamiento enorme no desborda.
class JsonChecker
{
public:
    explicit JsonChecker(const QString &text) : m_text(text) {}

    std::optional<Problem> run()
    {
        enum class Expect { Value, ValueOrClose, Key, KeyOrClose, Next, End };
        Expect expect = Expect::Value;
        QList<qsizetype> open;  // posición de cada llave o corchete sin cerrar
        qsizetype comma = 0;    // la última, por si sobra

        for (;;) {
            skipSpaces();
            if (m_at >= m_text.size()) {
                if (expect == Expect::End)
                    return std::nullopt;
                if (open.isEmpty())
                    return problem(m_at, message(QT_TRANSLATE_NOOP("MainWindow", "falta un valor")));
                return problem(open.last(),
                               message(QT_TRANSLATE_NOOP("MainWindow", "falta cerrar este «%1»"))
                                   .arg(m_text.at(open.last())));
            }
            const QChar c = m_text.at(m_at);
            if (c == QLatin1Char('/') || c == QLatin1Char('#'))
                return problem(m_at, message(QT_TRANSLATE_NOOP(
                                         "MainWindow", "JSON no admite comentarios")));
            if (expect == Expect::End)
                return problem(m_at, message(QT_TRANSLATE_NOOP(
                                         "MainWindow", "sobra texto después del final")));

            const bool closing = c == QLatin1Char('}') || c == QLatin1Char(']');
            if (closing) {
                const QChar opener = QLatin1Char(c == QLatin1Char('}') ? '{' : '[');
                if (open.isEmpty() || m_text.at(open.last()) != opener) {
                    if (open.isEmpty())
                        return problem(m_at, message(QT_TRANSLATE_NOOP(
                                                 "MainWindow", "este «%1» no cierra nada")).arg(c));
                    return problem(m_at,
                                   message(QT_TRANSLATE_NOOP(
                                       "MainWindow", "«%1» no cierra el «%2» de la línea %3"))
                                       .arg(c)
                                       .arg(m_text.at(open.last()))
                                       .arg(lineOf(m_text, open.last())));
                }
                if (expect == Expect::Key || (expect == Expect::Value && !m_afterColon))
                    return problem(comma, message(QT_TRANSLATE_NOOP("MainWindow", "sobra esta coma")));
                if (expect == Expect::Value)
                    return problem(m_at, message(QT_TRANSLATE_NOOP("MainWindow", "falta un valor")));
                open.removeLast();
                ++m_at;
                m_afterColon = false;
                expect = open.isEmpty() ? Expect::End : Expect::Next;
                continue;
            }

            if (expect == Expect::Next) {
                if (c != QLatin1Char(','))
                    return problem(m_at, message(QT_TRANSLATE_NOOP(
                                             "MainWindow", "falta una coma antes de esto")));
                comma = m_at++;
                expect = m_text.at(open.last()) == QLatin1Char('{') ? Expect::Key : Expect::Value;
                continue;
            }

            if (expect == Expect::Key || expect == Expect::KeyOrClose) {
                if (c != QLatin1Char('"'))
                    return problem(m_at, message(QT_TRANSLATE_NOOP(
                                             "MainWindow", "aquí va una clave entre comillas dobles")));
                if (auto wrong = string())
                    return wrong;
                skipSpaces();
                if (m_at >= m_text.size() || m_text.at(m_at) != QLatin1Char(':'))
                    return problem(m_at, message(QT_TRANSLATE_NOOP(
                                             "MainWindow", "faltan los dos puntos tras la clave")));
                ++m_at;
                m_afterColon = true;
                expect = Expect::Value;
                continue;
            }

            m_afterColon = false;
            if (c == QLatin1Char('{') || c == QLatin1Char('[')) {
                open.append(m_at++);
                expect = c == QLatin1Char('{') ? Expect::KeyOrClose : Expect::ValueOrClose;
                continue;
            }
            if (auto wrong = scalar())
                return wrong;
            expect = open.isEmpty() ? Expect::End : Expect::Next;
        }
    }

private:
    static std::optional<Problem> problem(qsizetype at, const QString &text)
    {
        return Problem{int(at), text};
    }

    void skipSpaces()
    {
        while (m_at < m_text.size()
               && (m_text.at(m_at) == QLatin1Char(' ') || m_text.at(m_at) == QLatin1Char('\t')
                   || m_text.at(m_at) == QLatin1Char('\n') || m_text.at(m_at) == QLatin1Char('\r')))
            ++m_at;
    }

    std::optional<Problem> string()
    {
        const qsizetype start = m_at++;
        for (; m_at < m_text.size(); ++m_at) {
            const QChar c = m_text.at(m_at);
            if (c == QLatin1Char('"')) {
                ++m_at;
                return std::nullopt;
            }
            if (c == QLatin1Char('\n'))
                break;
            if (c == QLatin1Char('\t'))
                return problem(m_at, message(QT_TRANSLATE_NOOP(
                                         "MainWindow", "un tabulador en un texto se escribe \\t")));
            if (c.unicode() < 0x20)  // no se ve: hay que decir cuál es
                return problem(m_at, message(QT_TRANSLATE_NOOP(
                                         "MainWindow", "el carácter de control U+%1 se escribe \\u%1"))
                                         .arg(c.unicode(), 4, 16, QLatin1Char('0')));
            if (c != QLatin1Char('\\'))
                continue;
            static const QRegularExpression escape(
                QStringLiteral("\\\\(?:[\"\\\\/bfnrt]|u[0-9A-Fa-f]{4})"));
            const int length = mdsyntax::matchAt(escape, m_text, m_at);
            if (length == 0)
                return problem(m_at, message(QT_TRANSLATE_NOOP(
                                         "MainWindow", "una barra invertida suelta se escribe \\\\")));
            m_at += length - 1;
        }
        return problem(start, message(QT_TRANSLATE_NOOP("MainWindow", "faltan las comillas de cierre")));
    }

    std::optional<Problem> scalar()
    {
        if (m_text.at(m_at) == QLatin1Char('"'))
            return string();
        static const QRegularExpression valid(QStringLiteral(
            "\\A(?:true|false|null|-?(?:0|[1-9]\\d*)(?:\\.\\d+)?(?:[eE][+-]?\\d+)?)\\z"),
            QRegularExpression::DontCaptureOption);
        const qsizetype start = m_at;
        while (m_at < m_text.size() && !m_text.at(m_at).isSpace()
               && !QStringLiteral(",:[]{}\"/").contains(m_text.at(m_at)))
            ++m_at;
        const QString word = m_text.mid(start, m_at - start);
        if (word.isEmpty())
            return problem(m_at, message(QT_TRANSLATE_NOOP("MainWindow", "falta un valor")));
        if (!valid.match(word).hasMatch())
            return problem(start, message(QT_TRANSLATE_NOOP(
                                     "MainWindow", "«%1» no es un valor válido")).arg(mdsyntax::leftWhole(word, 30)));
        return std::nullopt;
    }

    const QString &m_text;
    qsizetype m_at = 0;
    bool m_afterColon = false;
};

// Una DTD externa no se lee, así que sus entidades (`&nbsp;` en XHTML) no se pueden
// comprobar: se dan por buenas.
class AnyEntity : public QXmlStreamEntityResolver
{
public:
    bool externalDtd = false;
    QString resolveUndeclaredEntity(const QString &) override
    {
        return externalDtd ? QStringLiteral(" ") : QString();
    }
};

std::optional<Problem> checkXml(const QString &text)
{
    struct Open {
        QString name;
        qint64 line;
    };
    AnyEntity entities;
    QXmlStreamReader reader(mdxml::asVersion10(text));
    reader.setEntityResolver(&entities);
    QList<Open> open;
    while (!reader.atEnd()) {
        switch (reader.readNext()) {
        case QXmlStreamReader::DTD:
            entities.externalDtd = !reader.dtdSystemId().isEmpty();
            break;
        case QXmlStreamReader::StartElement:
            open.append({reader.qualifiedName().toString(), reader.lineNumber()});
            break;
        case QXmlStreamReader::EndElement:
            open.removeLast();
            break;
        default:
            break;
        }
    }
    if (!reader.hasError())
        return std::nullopt;
    QString what = reader.errorString();
    if (what.endsWith(QLatin1Char('.')))
        what.chop(1);
    if (!open.isEmpty())  // lo que casi siempre hace falta para encontrar el fallo
        what = message(QT_TRANSLATE_NOOP("MainWindow", "%1 (etiqueta abierta: <%2>, línea %3)"))
                   .arg(what, open.last().name, QString::number(open.last().line));
    // El lector se para justo después de lo que está mal.
    return Problem{int(qBound<qint64>(0, reader.characterOffset() - 1, text.size())), what};
}

}  // namespace

std::optional<Problem> check(const QString &text, mdformat::Check what)
{
    if (what == mdformat::Check::None || text.trimmed().isEmpty())
        return std::nullopt;
    return what == mdformat::Check::Json ? JsonChecker(text).run() : checkXml(text);
}

}  // namespace mdcheck
