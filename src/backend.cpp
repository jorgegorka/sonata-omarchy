#include "backend.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

Backend::Backend(const QString &directory, QObject *parent)
    : QObject(parent), m_directory(directory.isEmpty() ? defaultDirectory() : directory) {
    load();
}

QString Backend::defaultDirectory() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return (base.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/share") : base) + QStringLiteral("/sonata-omarchy");
}

void Backend::setDraft(const QString &draft) {
    if (draft == m_draft)
        return;
    m_draft = draft;
    emit draftChanged();
}

QString Backend::notice() const {
    // Literal tr() calls so each sentence is a catalog key. The key stored on
    // the object is that same English sentence.
    if (m_noticeKey == QLatin1String("The board file could not be read."))
        return tr("The board file could not be read.");
    if (m_noticeKey == QLatin1String("The board file could not be read, so this request was not saved."))
        return tr("The board file could not be read, so this request was not saved.");
    if (m_noticeKey == QLatin1String("The request could not be saved."))
        return tr("The request could not be saved.");
    return {};
}

void Backend::retranslate() {
    emit noticeChanged();
}

bool Backend::hasUnsentDraft() const {
    return !m_draft.trimmed().isEmpty();
}

int Backend::openCount() const {
    int count = 0;
    for (const auto &task : m_tasks)
        if (!task.done)
            ++count;
    return count;
}

QVariantList Backend::openTasks() const {
    return tasks(false);
}

QVariantList Backend::doneTasks() const {
    return tasks(true);
}

QVariantList Backend::tasks(bool done) const {
    QVariantList list;
    for (const auto &task : m_tasks)
        if (task.done == done)
            list.append(toMap(task));
    return list;
}

QVariantMap Backend::toMap(const Task &task) {
    const int split = task.text.indexOf('\n');
    const QString title = (split < 0 ? task.text : task.text.left(split)).trimmed();
    const QString body = split < 0 ? QString() : task.text.mid(split + 1).trimmed();
    return {
        // "id" is reserved in QML, so the role the delegate reads is taskId.
        {QStringLiteral("taskId"), task.id},
        {QStringLiteral("title"), title},
        {QStringLiteral("body"), body},
        {QStringLiteral("created"), task.created},
    };
}

void Backend::setNoticeKey(const QString &key) {
    if (key == m_noticeKey)
        return;
    m_noticeKey = key;
    emit noticeChanged();
}

void Backend::send() {
    const QString text = m_draft.trimmed();
    if (text.isEmpty()) {
        emit requestFocus();
        return;
    }
    // A board we could not read is left untouched. Writing now would replace
    // whatever is in the file with an empty list plus this one request.
    if (!m_readable) {
        setNoticeKey(QStringLiteral("The board file could not be read, so this request was not saved."));
        return;
    }

    Task task;
    task.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    task.text = text;
    task.created = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    task.done = false;
    m_tasks.prepend(task);
    if (!save()) {
        m_tasks.removeFirst();
        setNoticeKey(QStringLiteral("The request could not be saved."));
        return;
    }

    m_draft.clear();
    setNoticeKey({});
    emit draftChanged();
    emit tasksChanged();
}

void Backend::markDone(const QString &taskId) {
    if (!m_readable || taskId.isEmpty())
        return;
    for (auto &task : m_tasks) {
        if (task.id != taskId || task.done)
            continue;
        task.done = true;
        if (!save()) {
            task.done = false;
            setNoticeKey(QStringLiteral("The request could not be saved."));
            return;
        }
        setNoticeKey({});
        emit tasksChanged();
        return;
    }
}

void Backend::load() {
    QFile file(m_directory + QStringLiteral("/board.json"));
    if (!file.exists())
        return;
    if (!file.open(QIODevice::ReadOnly)) {
        m_readable = false;
        m_noticeKey = QStringLiteral("The board file could not be read.");
        return;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    const QJsonValue tasks = document.object().value(QStringLiteral("tasks"));
    if (error.error != QJsonParseError::NoError || !document.isObject() || !tasks.isArray()) {
        m_readable = false;
        m_noticeKey = QStringLiteral("The board file could not be read.");
        return;
    }

    for (const auto &value : tasks.toArray()) {
        const QJsonObject object = value.toObject();
        const QString text = object.value(QStringLiteral("text")).toString().trimmed();
        const QString id = object.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || text.isEmpty())
            continue;
        Task task;
        task.id = id;
        task.text = text;
        task.created = object.value(QStringLiteral("created")).toString();
        task.done = object.value(QStringLiteral("done")).toBool();
        m_tasks.append(task);
    }
}

bool Backend::save() {
    // QSaveFile writes beside the target and renames over it on commit, so a
    // crash mid-write cannot leave a half-written board.
    QDir().mkpath(m_directory);
    QSaveFile file(m_directory + QStringLiteral("/board.json"));
    if (!file.open(QIODevice::WriteOnly))
        return false;

    QJsonArray tasks;
    for (const auto &task : m_tasks) {
        QJsonObject object;
        object.insert(QStringLiteral("id"), task.id);
        object.insert(QStringLiteral("text"), task.text);
        object.insert(QStringLiteral("created"), task.created);
        object.insert(QStringLiteral("done"), task.done);
        tasks.append(object);
    }
    QJsonObject root;
    root.insert(QStringLiteral("tasks"), tasks);
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size())
        return false;
    return file.commit();
}
