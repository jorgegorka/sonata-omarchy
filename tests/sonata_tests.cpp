#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class SonataTests : public QObject {
    Q_OBJECT

private slots:
    void sendAddsARequest()
    {
        QTemporaryDir dir;
        Backend backend(dir.path());
        backend.setDraft("Collect the cues\nMark the entries.");
        backend.send();

        QCOMPARE(backend.openCount(), 1);
        QCOMPARE(backend.draft(), QString());
        const QVariantMap task = backend.openTasks().first().toMap();
        QCOMPARE(task.value("title").toString(), QString("Collect the cues"));
        QCOMPARE(task.value("body").toString(), QString("Mark the entries."));
        QVERIFY(!task.value("taskId").toString().isEmpty());

        QFile file(dir.filePath("board.json"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto saved = QJsonDocument::fromJson(file.readAll()).object().value("tasks").toArray();
        QCOMPARE(saved.size(), 1);
        QVERIFY(!QFile::exists(dir.filePath("board.json.tmp")));
    }

    void newestRequestIsFirst()
    {
        QTemporaryDir dir;
        Backend backend(dir.path());
        backend.setDraft("First");
        backend.send();
        backend.setDraft("Second");
        backend.send();
        QCOMPARE(backend.openTasks().first().toMap().value("title").toString(), QString("Second"));
    }

    void blankDraftAsksForFocus()
    {
        QTemporaryDir dir;
        Backend backend(dir.path());
        QSignalSpy spy(&backend, &Backend::requestFocus);
        backend.setDraft("   \n");
        backend.send();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(backend.openCount(), 0);
        QVERIFY(!backend.hasUnsentDraft());
    }

    void markDoneMovesTheRequest()
    {
        QTemporaryDir dir;
        Backend backend(dir.path());
        backend.setDraft("Rewrite the bridge");
        backend.send();
        const QString id = backend.openTasks().first().toMap().value("taskId").toString();
        backend.markDone(id);
        QCOMPARE(backend.openCount(), 0);
        QCOMPARE(backend.doneTasks().size(), 1);
        backend.markDone(id);
        QCOMPARE(backend.doneTasks().size(), 1);
        backend.markDone(QStringLiteral("missing"));
        QCOMPARE(backend.doneTasks().size(), 1);

        Backend again(dir.path());
        QCOMPARE(again.openCount(), 0);
        QCOMPARE(again.doneTasks().first().toMap().value("title").toString(), QString("Rewrite the bridge"));
    }

    void failedSaveKeepsTheDraft()
    {
        QTemporaryDir dir;
        const QString blocked = dir.filePath("blocked");
        QVERIFY(write(blocked, "x"));
        Backend backend(blocked);
        backend.setDraft("Keep me");
        backend.send();
        QCOMPARE(backend.openCount(), 0);
        QCOMPARE(backend.draft(), QString("Keep me"));
        QCOMPARE(backend.notice(), QString("The request could not be saved."));
        QVERIFY(backend.hasUnsentDraft());
    }

    void corruptBoardIsLeftAlone()
    {
        QTemporaryDir dir;
        QVERIFY(write(dir.filePath("board.json"), "{"));
        Backend backend(dir.path());
        QVERIFY(!backend.boardReadable());
        QCOMPARE(backend.notice(), QString("The board file could not be read."));
        QCOMPARE(backend.openCount(), 0);
        backend.setDraft("Do not replace the file");
        backend.send();
        QCOMPARE(backend.draft(), QString("Do not replace the file"));
        QCOMPARE(backend.notice(), QString("The board file could not be read, so this request was not saved."));

        QFile file(dir.filePath("board.json"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("{"));
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        QVERIFY(write(dir.filePath("theme/colors.toml"), "accent = \"#112233\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Send").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        QVERIFY(write(dir.filePath("language"), "pt-BR\n"));
        QVERIFY(write(dir.filePath("pt.json"), R"({"Send": "Enviar", "Open": "Abrir"})"));
        QVERIFY(write(dir.filePath("pt-BR.json"), R"({"Send": "Enviar agora"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Send"), QString("Enviar agora"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        QVERIFY(write(dir.filePath("language"), "ru\n"));
        QVERIFY(write(dir.filePath("en.json"), R"({"%n open": {"one": "%n open", "other": "%n open"}})"));
        QVERIFY(write(dir.filePath("ru.json"),
                      R"({"%n open": {"one": "%n открытая", "few": "%n открытые", "many": "%n открытых", "other": "%n открытой"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n open", nullptr, 21), QString("%n открытая"));
        QCOMPARE(translator.translate("Main", "%n open", nullptr, 22), QString("%n открытые"));
        QCOMPARE(translator.translate("Main", "%n open", nullptr, 25), QString("%n открытых"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

    void danishCatalogTranslatesTheBoard()
    {
        QTemporaryDir dir;
        QVERIFY(write(dir.filePath("language"), "da\n"));
        Translator translator(dir.filePath("language"), QStringLiteral(SONATA_SOURCE) + "/src/i18n");
        QCOMPARE(translator.language(), QString("da"));
        QCOMPARE(translator.translate("Main", "Agents are not connected yet."),
                 QString("Agenter er ikke forbundet endnu."));
        QCOMPARE(translator.translate("Main", "%n open", nullptr, 1), QString("%n åben"));
        QCOMPARE(translator.translate("Main", "%n open", nullptr, 2), QString("%n åbne"));
        QCOMPARE(translator.translate("Main", "Keep writing"), QString("Fortsæt med at skrive"));
    }

private:
    static bool write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
    }
};

QTEST_MAIN(SonataTests)
#include "sonata_tests.moc"
