#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QJsonDocument>
#include <QMutex>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QQmlEngine;
class QJSEngine;

// Careful reading and writing of the JSON files in the app data folder.
//
// Every store loads and saves through these two functions so that a file that exists but cannot be read
// (locked for a moment by a virus scanner or indexer, cut short, damaged) is never mistaken for "no data"
// and overwritten with an empty one:
//  - after each successful save, the same bytes are also written to "<file>.bak";
//  - a read is retried a few times; if the file still cannot be opened or parsed, "<file>.bak" is used;
//  - a file that could not be read is first copied aside as "<name>.unreadable-<yyyyMMdd-HHmmss>.json"
//    (never deleted; an empty file has nothing to keep). If even that copy cannot be made, the file is not
//    saved over until it can be; changes go to "<file>.bak" instead, which loads while the file is unreadable.
namespace persist {

enum class ReadStatus {
    Missing, // neither the file nor its .bak exists: start empty
    Ok,      // `doc` and `bytes` hold the data (from the file, or from its .bak if `fromBackup`)
    Failed,  // the file exists but neither it nor a .bak could be read
};

struct ReadResult {
    ReadStatus status = ReadStatus::Missing;
    QJsonDocument doc;
    QByteArray bytes;
    bool fromBackup = false;
    // Set when the main file could not be read: where it was copied aside (empty if it could not be).
    QString asidePath;
};

// A store's own check of what it reads (for example a format tag). A document it rejects is treated as damaged.
using Accept = std::function<bool(const QJsonDocument&)>;

ReadResult readJson(const QString& path, const Accept& accept = {});
// Writes `bytes` to `path` atomically, retrying a locked target, then refreshes "<path>.bak".
bool writeJson(const QString& path, const QByteArray& bytes);
// Deletes `path` and its .bak, for a file that has served its purpose.
void removeJson(const QString& path);

// The .bak copy kept next to `path`.
QString backupPath(const QString& path);
// True for the safety files this layer makes (".bak" copies and ".unreadable-" copies), which backups leave out.
bool isSafetyFile(const QString& fileName);
bool isUnreadableCopy(const QString& fileName);

} // namespace persist

// What Settings shows about local storage: where the data folder is, when the app last saved, the last save
// that failed (empty once every file that failed has been saved again), and any file that could not be read
// at all this run (neither it nor its .bak), so missing data is never silent.
class StorageStatus : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString dataFolder READ dataFolder CONSTANT)
    Q_PROPERTY(QString lastSaved READ lastSaved NOTIFY changed)
    Q_PROPERTY(QString lastSaveError READ lastSaveError NOTIFY changed)
    Q_PROPERTY(QString readProblem READ readProblem NOTIFY changed)

public:
    static StorageStatus* instance();
    static StorageStatus* create(QQmlEngine*, QJSEngine*);

    QString dataFolder() const;
    QString lastSaved() const;
    QString lastSaveError() const;
    QString readProblem() const;

    void recordSuccess(const QString& path);
    void recordFailure(const QString& path, const QString& reason);
    // `aside` is where the unreadable file was copied (empty if it was empty or could not be copied);
    // `kept` is true when it could not be copied and so will not be overwritten.
    void recordUnreadable(const QString& path, const QString& aside, bool kept);

signals:
    void changed();

private:
    explicit StorageStatus(QObject* parent = nullptr);

    mutable QMutex mutex_;
    QDateTime lastSaved_;
    // File (relative to the data folder) -> reason, for files whose latest save failed.
    QHash<QString, QString> failures_;
    QString lastFailedFile_;
    QStringList readProblems_;
    QSet<QString> keptUnreadable_;
};
