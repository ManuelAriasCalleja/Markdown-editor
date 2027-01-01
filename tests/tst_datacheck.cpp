#include <QtTest>

#include <QJsonDocument>

#include "datacheck.h"

using mdformat::Check;

// El sitio del error se marca en el texto con «^» delante; sin marca, está bien escrito.
class TestDataCheck : public QObject
{
    Q_OBJECT

private slots:
    void json_data();
    void json();
    void agreesWithQt();
    void xml_data();
    void xml();
    void hugeNesting();
};

void TestDataCheck::json_data()
{
    QTest::addColumn<QString>("marked");
    QTest::addColumn<QString>("message");
    const auto row = [](const char *text, const char *message = "") {
        QTest::newRow(text) << QString::fromUtf8(text) << QString::fromUtf8(message);
    };
    row("");
    row(" \n ");
    row("{\"a\": [1, -0.5e+3, \"\\u00e1\\n\", {}, [], true, null]}\n");
    row("\"solo\"");
    row("{\"a\": 1^,}", "sobra esta coma");
    row("[1^, ]", "sobra esta coma");
    row("{\"a\": 1\n ^\"b\": 2}", "falta una coma");
    row("[1 ^2]", "falta una coma");
    row("{\"a\" ^1}", "dos puntos");
    row("{\"a\": ^}", "falta un valor");
    row("[^,1]", "falta un valor");
    row("{^a: 1}", "clave entre comillas");
    row("{^'a': 1}", "clave entre comillas");
    row("^{\"a\": [1]", "falta cerrar este «{»");
    row("{\"a\": ^[1", "falta cerrar este «[»");
    row("{\n\"a\": [1^}", "«}» no cierra el «[» de la línea 2");
    row("[1]^]", "sobra texto");
    row("^]", "no cierra nada");
    row("{} ^x", "sobra texto");
    row("[^01]", "no es un valor");
    row("[^True]", "no es un valor");
    row("[^\"abc\n]", "comillas de cierre");
    row("[\"a^\\x\"]", "barra invertida");
    row("[\"a^\tb\"]", "tabulador");
    row("[\"a^\x1b[0m\"]", "\\u001b");
    row("[\"a^\x01\"]", "U+0001");
    row("{ ^// nota\n}", "comentarios");
}

void TestDataCheck::json()
{
    QFETCH(QString, marked);
    QFETCH(QString, message);
    const qsizetype at = marked.indexOf(QLatin1Char('^'));
    if (at >= 0)
        marked.remove(at, 1);
    const auto problem = mdcheck::check(marked, Check::Json);
    QCOMPARE(problem.has_value(), at >= 0);
    if (!problem)
        return;
    QVERIFY2(problem->message.contains(message), qPrintable(problem->message));
    QCOMPARE(problem->position, int(at));
}

// Variaciones de un JSON quitando, repitiendo y cambiando caracteres: bien o mal, tiene que
// decir lo mismo que el analizador de Qt.
void TestDataCheck::agreesWithQt()
{
    const QString base = QStringLiteral("{\"a\":[1,-2.5e3,true],\"b\":{\"c\":\"x\\ny\"},\"d\":[]}");
    const auto compare = [](const QString &text) {
        QJsonParseError error;
        QJsonDocument::fromJson(text.toUtf8(), &error);
        const bool ok = error.error == QJsonParseError::NoError;
        if (mdcheck::check(text, Check::Json).has_value() != ok)
            return true;
        // Qt pasa por alto algunos números mal escritos (`-2.`, `1e`).
        static const QRegularExpression number(QStringLiteral("\\d[.eE]|-|\\b0\\d"));
        return ok && text.contains(number);
    };
    for (int i = 0; i < base.size(); ++i) {
        QVERIFY2(compare(QString(base).remove(i, 1)), qPrintable(QString(base).remove(i, 1)));
        for (const char c : {',', ':', '"', '[', ']', '{', '}', '\\', '1', ' '}) {
            const QString in = QString(base).insert(i, QLatin1Char(c));
            QVERIFY2(compare(in), qPrintable(in));
            const QString over = QString(base).replace(i, 1, QLatin1Char(c));
            QVERIFY2(compare(over), qPrintable(over));
        }
    }
}

void TestDataCheck::xml_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("line");  // 0 = bien
    QTest::addColumn<QString>("message");
    QTest::newRow("bien") << "<?xml version='1.0' encoding='ISO-8859-1'?>\n<a>ñ</a>\n" << 0 << "";
    QTest::newRow("cruzadas") << "<a>\n<b>\n</a>\n" << 3 << "<b>, línea 2";
    QTest::newRow("sin cerrar") << "<a>\n<b>\n</b>\n\n" << 3 << "<a>, línea 1";
    QTest::newRow("entidad") << "<a>\n&nbsp;</a>" << 2 << "nbsp";
    QTest::newRow("entidad de una DTD externa")
        << "<!DOCTYPE html PUBLIC 'x' 'y'>\n<a>&nbsp;</a>" << 0 << "";
    QTest::newRow("xml 1.1") << "<?xml version=\"1.1\"?>\n<a><b c='&#1;&#x1F;'/>&#31;</a>" << 0 << "";
    QTest::newRow("xml 1.1 con un error") << "<?xml version='1.1'?>\n<a>\n&#1;</b></a>" << 3 << "<a>, línea 2";
    QTest::newRow("carácter cero") << "<?xml version='1.1'?>\n<a>&#0;</a>" << 2 << "";
    QTest::newRow("control en la 1.0") << "<?xml version='1.0'?>\n<a>&#1;</a>" << 2 << "";
    QTest::newRow("dos raíces") << "<a/>\n<b/>" << 2 << "";
    QTest::newRow("planos astrales") << QString::fromUtf8("<a>𠮷𠮷\n𠮷<b x=1/></a>") << 2 << "<a>";
}

void TestDataCheck::xml()
{
    QFETCH(QString, text);
    QFETCH(int, line);
    QFETCH(QString, message);
    const auto problem = mdcheck::check(text, Check::Xml);
    QCOMPARE(problem.has_value(), line > 0);
    if (!problem)
        return;
    QVERIFY2(problem->message.contains(message), qPrintable(problem->message));
    int at = qMin(problem->position, int(text.size()) - 1);
    while (at > 0 && text.at(at).isSpace())
        --at;
    QCOMPARE(int(text.left(at).count(QLatin1Char('\n'))) + 1, line);
}

void TestDataCheck::hugeNesting()
{
    const QString deep(200000, QLatin1Char('['));
    QCOMPARE(mdcheck::check(deep, Check::Json)->position, 199999);
    QVERIFY(!mdcheck::check(deep + QString(200000, QLatin1Char(']')), Check::Json));
    // Y un archivo grande, en un tiempo razonable.
    QElapsedTimer t;
    t.start();
    const QString big = QStringLiteral("[%1null]")
                            .arg(QStringLiteral("{\"a\":[1,\"\\n\"]},").repeated(40000));
    QVERIFY(!mdcheck::check(big, Check::Json));
    QVERIFY2(t.elapsed() < 5000, qPrintable(QString::number(t.elapsed())));
}

QTEST_GUILESS_MAIN(TestDataCheck)
#include "tst_datacheck.moc"
