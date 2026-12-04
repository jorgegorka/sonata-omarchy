#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// The board of requests. C++ owns the list and the file; QML only shows it
// and asks for the two actions, send and mark done.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString draft READ draft WRITE setDraft NOTIFY draftChanged)
    Q_PROPERTY(QVariantList openTasks READ openTasks NOTIFY tasksChanged)
    Q_PROPERTY(QVariantList doneTasks READ doneTasks NOTIFY tasksChanged)
    Q_PROPERTY(int openCount READ openCount NOTIFY tasksChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)
    Q_PROPERTY(bool boardReadable READ boardReadable NOTIFY noticeChanged)

public:
    // An empty directory uses ~/.local/share/sonata-omarchy. The Tauri app
    // already keeps its database in ~/.local/share/sonata, and this window
    // must not write there.
    explicit Backend(const QString &directory = {}, QObject *parent = nullptr);

    QString draft() const { return m_draft; }
    void setDraft(const QString &draft);
    QVariantList openTasks() const;
    QVariantList doneTasks() const;
    int openCount() const;
    QString notice() const;
    bool boardReadable() const { return m_readable; }
    bool hasUnsentDraft() const;

    Q_INVOKABLE void send();
    Q_INVOKABLE void markDone(const QString &taskId);

public slots:
    // The notice is translated when it is read, so a language switch has to
    // tell QML to ask again.
    void retranslate();

signals:
    void draftChanged();
    void tasksChanged();
    void noticeChanged();
    void requestFocus();

private:
    struct Task {
        QString id;
        QString text;
        QString created;
        bool done = false;
    };

    static QString defaultDirectory();
    void load();
    bool save();
    void setNoticeKey(const QString &key);
    QVariantList tasks(bool done) const;
    static QVariantMap toMap(const Task &task);

    QString m_directory;
    QString m_draft;
    QString m_noticeKey;
    bool m_readable = true;
    QList<Task> m_tasks;
};
