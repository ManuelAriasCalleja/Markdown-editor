#include <QtTest>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include "spellchecker.h"

// Pruebas del motor (Hunspell). Dependen de que haya diccionarios del sistema
// instalados; si no, se saltan (QSKIP) para no romper en entornos sin ellos.
class TestSpellChecker : public QObject
{
    Q_OBJECT

private:
    // Carga el primer idioma disponible que empiece por `prefix`, o salta.
    static QString anyLanguage(SpellChecker &c, const QString &prefix)
    {
        for (const QString &l : SpellChecker::availableLanguages())
            if (l.startsWith(prefix) && c.setLanguage(l))
                return l;
        return QString();
    }

private slots:
    void unavailableWhenNoLanguageLoaded();
    void checksEnglishWords();
    void suggestsForMisspelling();
    void ignoreAndPersonalMakeWordCorrect();
    void dictionariesInOldEncodings();
};

void TestSpellChecker::unavailableWhenNoLanguageLoaded()
{
    SpellChecker c;
    QVERIFY(!c.isAvailable());
    // Sin diccionario, no marca nada como erróneo.
    QVERIFY(c.isCorrect(QStringLiteral("xyzzyqwerty")));
    QVERIFY(c.suggestions(QStringLiteral("xyzzy")).isEmpty());
    // Idioma inexistente: queda sin cargar.
    QVERIFY(!c.setLanguage(QStringLiteral("zz")));
    QVERIFY(!c.isAvailable());
}

void TestSpellChecker::checksEnglishWords()
{
    SpellChecker c;
    const QString lang = anyLanguage(c, QStringLiteral("en"));
    if (lang.isEmpty())
        QSKIP("No hay diccionario en_* instalado");
    QVERIFY(c.isAvailable());
    QVERIFY(c.isCorrect(QStringLiteral("house")));
    QVERIFY(c.isCorrect(QStringLiteral("Hello")));
    QVERIFY(!c.isCorrect(QStringLiteral("housse")));   // errata
    QVERIFY(!c.isCorrect(QStringLiteral("teh")));
}

void TestSpellChecker::suggestsForMisspelling()
{
    SpellChecker c;
    if (anyLanguage(c, QStringLiteral("en")).isEmpty())
        QSKIP("No hay diccionario en_* instalado");
    const QStringList sug = c.suggestions(QStringLiteral("housse"));
    QVERIFY(!sug.isEmpty());
    QVERIFY(sug.contains(QStringLiteral("house")));
}

void TestSpellChecker::ignoreAndPersonalMakeWordCorrect()
{
    SpellChecker c;
    if (anyLanguage(c, QStringLiteral("en")).isEmpty())
        QSKIP("No hay diccionario en_* instalado");
    const QString w = QStringLiteral("zzqquux");
    QVERIFY(!c.isCorrect(w));
    c.ignoreWord(w);
    QVERIFY(c.isCorrect(w));

    const QString p = QStringLiteral("Anthropic");
    c.addToPersonal(p);
    QVERIFY(c.isCorrect(p));
    QVERIFY(c.personalWords().contains(p));
}

void TestSpellChecker::dictionariesInOldEncodings()
{
    if (!SpellChecker::isEngineAvailable())
        QSKIP("sin Hunspell");
    QStandardPaths::setTestModeEnabled(true);  // la carpeta del usuario, de pruebas
    const QDir dir(SpellChecker::userDictionaryDir());
    QVERIFY(QDir().mkpath(dir.path()));
    const auto write = [&dir](const QString &name, const QByteArray &bytes) {
        QFile file(dir.filePath(name));
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
    };
    QVERIFY(write(QStringLiteral("qa.aff"), "SET ISO8859-2\nTRY o\xF3\xB3\n"));
    QVERIFY(write(QStringLiteral("qa.dic"), "2\n\xBF\xF3\xB3w\nkot\n"));  // żółw
    QVERIFY(write(QStringLiteral("qb.aff"), "SET ISO8859-15\nWORDCHARS '\n"));
    QVERIFY(write(QStringLiteral("qb.dic"), "3\nc\xBDur\nperch\xE9\nl'amico\n"));  // cœur
    QVERIFY(write(QStringLiteral("qc.aff"), "SET INVENTADA\n"));
    QVERIFY(write(QStringLiteral("qc.dic"), "1\nuno\n"));

    SpellChecker c;
    QVERIFY(c.setLanguage(QStringLiteral("qa")));
    QVERIFY(c.isCorrect(QStringLiteral("żółw")));
    QVERIFY(c.isCorrect(QStringLiteral("kot")));
    QVERIFY(!c.isCorrect(QStringLiteral("żolw")));
    QVERIFY(!c.isCorrect(QStringLiteral("niño")));  // la ñ no está en esa codificación
    // Con las tildes sueltas o un guion opcional es la misma palabra.
    const QString loose = QStringLiteral("żółw").normalized(QString::NormalizationForm_D);
    QVERIFY(c.isCorrect(loose));
    QVERIFY(c.isCorrect(QStringLiteral("ko\u00ADt")));
    QVERIFY(c.isCorrect(QStringLiteral("ko\u200Ct")));
    QVERIFY(c.suggestions(loose + QLatin1Char('w')).contains(QStringLiteral("żółw")));
    c.ignoreWord(QStringLiteral("xó").normalized(QString::NormalizationForm_D));
    QVERIFY(c.isCorrect(QStringLiteral("xó")));
    QVERIFY(c.suggestions(QStringLiteral("żółww")).contains(QStringLiteral("żółw")));
    c.addToPersonal(QStringLiteral("łąka"));
    QVERIFY(c.isCorrect(QStringLiteral("łąka")));

    QVERIFY(c.setLanguage(QStringLiteral("qb")));
    QVERIFY(c.isCorrect(QStringLiteral("cœur")));
    QVERIFY(c.isCorrect(QStringLiteral("perché")));
    QVERIFY(c.isCorrect(QStringLiteral("l’amico")));

    // Uno que no se sabe leer no marca nada.
    QVERIFY(c.setLanguage(QStringLiteral("qc")));
    QVERIFY(c.isCorrect(QStringLiteral("niño")));
    for (const char *name : {"qa", "qb", "qc"})
        for (const char *ext : {".aff", ".dic"})
            QFile::remove(dir.filePath(QLatin1String(name) + QLatin1String(ext)));
}

QTEST_MAIN(TestSpellChecker)
#include "tst_spellchecker.moc"
