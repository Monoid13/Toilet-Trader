#include "persist.h"

#include <QDate>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonParseError>
#include <QMutexLocker>
#include <QQmlEngine>
#include <QSaveFile>
#include <QSet>
#include <QStringList>
#include <QStandardPaths>
#include <QThread>

namespace persist {

namespace {
constexpr int kAttempts = 3;
constexpr int kRetryMs = 100;
const QString kBak = QStringLiteral(".bak");
const QString kUnreadable = QStringLiteral(".unreadable-");

// Files that exist but could not be read or copied aside: saving over them is refused until they can be.
QMutex protectedMutex;
QSet<QString> protectedPaths;

void protect(const QString& path)
{
    QMutexLocker lock(&protectedMutex);
    protectedPaths.insert(path);
}

void unprotect(const QString& path)
{
    QMutexLocker lock(&protectedMutex);
    protectedPaths.remove(path);
}

bool isProtected(const QString& path)
{
    QMutexLocker lock(&protectedMutex);
    return protectedPaths.contains(path);
}

// Reads the whole file, retrying briefly: on Windows a scanner or indexer can hold a fresh file for a moment.
bool readBytes(const QString& path, QByteArray* bytes, QString* why)
{
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        if (attempt > 0)
            QThread::msleep(kRetryMs);
        QFile file(path);
        if (file.open(QIODevice::ReadOnly)) {
            *bytes = file.readAll();
            if (file.error() == QFileDevice::NoError)
                return true;
        }
        *why = file.errorString();
    }
    return false;
}

bool parse(const QByteArray& bytes, const Accept& accept, QJsonDocument* doc)
{
    QJsonParseError err;
    *doc = QJsonDocument::fromJson(bytes, &err);
    return err.error == QJsonParseError::NoError && !doc->isNull() && (!accept || accept(*doc));
}

// Writes atomically. Falls back to writing in place where a temporary file cannot be made next to the target
// (some Android and network folders), and retries a commit that fails because the target is briefly locked.
bool saveBytes(const QString& path, const QByteArray& bytes, QString* why)
{
    for (int attempt = 0; attempt < kAttempts; ++attempt) {
        if (attempt > 0)
            QThread::msleep(kRetryMs * attempt);
        QSaveFile file(path);
        file.setDirectWriteFallback(true);
        if (!file.open(QIODevice::WriteOnly)) {
            *why = file.errorString();
            continue;
        }
        if (file.write(bytes) != bytes.size()) {
            *why = file.errorString();
            file.cancelWriting();
            continue;
        }
        if (file.commit())
            return true;
        *why = file.errorString();
    }
    return false;
}

// "stats.json" -> "stats"
QString stem(const QString& fileName)
{
    return fileName.endsWith(QLatin1String(".json"), Qt::CaseInsensitive) ? fileName.chopped(5) : fileName;
}

// Copies a file that could not be read or parsed to "<name>.unreadable-<time>.json" beside it. `bytes` is what
// was read, or null if the file could not even be opened. Returns the copy's path, or empty if none could be made.
QString setAside(const QString& path, const QByteArray* bytes)
{
    const QFileInfo info(path);
    const QDir dir = info.absoluteDir();
    const QString base = stem(info.fileName());

    // The same damaged file seen on an earlier start is already kept.
    if (bytes) {
        const QStringList earlier = dir.entryList({base + kUnreadable + QStringLiteral("*.json")}, QDir::Files);
        for (const QString& name : earlier) {
            QFile old(dir.filePath(name));
            if (old.size() == bytes->size() && old.open(QIODevice::ReadOnly) && old.readAll() == *bytes)
                return old.fileName();
        }
    }

    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QString aside = dir.filePath(base + kUnreadable + stamp + QStringLiteral(".json"));
    for (int n = 2; QFileInfo::exists(aside); ++n)
        aside = dir.filePath(base + kUnreadable + stamp + QStringLiteral("-%1.json").arg(n));

    QString why;
    if (bytes ? saveBytes(aside, *bytes, &why) : QFile::copy(path, aside))
        return aside;
    return {};
}
} // namespace

QString backupPath(const QString& path)
{
    return path + kBak;
}

bool isUnreadableCopy(const QString& fileName)
{
    return fileName.contains(kUnreadable);
}

bool isSafetyFile(const QString& fileName)
{
    return fileName.endsWith(kBak) || isUnreadableCopy(fileName);
}

ReadResult readJson(const QString& path, const Accept& accept)
{
    ReadResult result;
    if (QFileInfo::exists(path)) {
        QByteArray bytes;
        QString why;
        const bool opened = readBytes(path, &bytes, &why);
        if (opened && parse(bytes, accept, &result.doc)) {
            result.status = ReadStatus::Ok;
            result.bytes = bytes;
            unprotect(path);
            return result;
        }
        result.status = ReadStatus::Failed;
        if (opened && bytes.trimmed().isEmpty()) {
            // An empty file (cut short before anything was written) holds nothing worth keeping.
            qWarning("%s is empty.", qPrintable(path));
        } else if (opened && !(result.asidePath = setAside(path, &bytes)).isEmpty()) {
            qWarning("Could not read %s (it is damaged); a copy was kept as %s.", qPrintable(path),
                     qPrintable(QFileInfo(result.asidePath).fileName()));
        } else if (!opened && !(result.asidePath = setAside(path, nullptr)).isEmpty()) {
            qWarning("Could not read %s (%s); a copy was kept as %s.", qPrintable(path), qPrintable(why),
                     qPrintable(QFileInfo(result.asidePath).fileName()));
        } else {
            protect(path);
            qWarning("Could not read %s (%s) or copy it aside; it will not be overwritten.", qPrintable(path),
                     qPrintable(opened ? QStringLiteral("it is damaged") : why));
        }
    }

    const QString bak = backupPath(path);
    if (QFileInfo::exists(bak)) {
        QByteArray bytes;
        QString why;
        QJsonDocument doc;
        if (readBytes(bak, &bytes, &why) && parse(bytes, accept, &doc)) {
            result.status = ReadStatus::Ok;
            result.doc = doc;
            result.bytes = bytes;
            result.fromBackup = true;
            qWarning("Loaded %s from its backup copy.", qPrintable(QFileInfo(path).fileName()));
            return result;
        }
        result.status = ReadStatus::Failed;
    }
    if (result.status == ReadStatus::Failed)
        StorageStatus::instance()->recordUnreadable(path, result.asidePath, isProtected(path));
    return result;
}

bool writeJson(const QString& path, const QByteArray& bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());

    if (isProtected(path)) {
        // Keep the file that could not be read before replacing it, unless it turns out to match its .bak
        // (it was only locked for a while, and the .bak it matches is what was loaded).
        QByteArray old, bak;
        QString why;
        const auto matchesBak = [&] {
            return QFileInfo::exists(backupPath(path)) && readBytes(backupPath(path), &bak, &why) && bak == old;
        };
        if (!QFileInfo::exists(path)
            || (readBytes(path, &old, &why) && (matchesBak() || !setAside(path, &old).isEmpty()))) {
            unprotect(path);
        } else {
            // Keep this run's changes in the .bak, which is what loads while the file stays unreadable.
            QString bakWhy;
            saveBytes(backupPath(path), bytes, &bakWhy);
            StorageStatus::instance()->recordFailure(
                path, QStringLiteral("the saved copy could not be read, so it was left untouched"));
            return false;
        }
    }

    QString why;
    if (!saveBytes(path, bytes, &why)) {
        qWarning("Could not save %s: %s", qPrintable(path), qPrintable(why));
        StorageStatus::instance()->recordFailure(path, why);
        return false;
    }
    QString bakWhy;
    if (!saveBytes(backupPath(path), bytes, &bakWhy))
        qWarning("Could not refresh the backup copy of %s: %s", qPrintable(path), qPrintable(bakWhy));
    StorageStatus::instance()->recordSuccess(path);
    return true;
}

void removeJson(const QString& path)
{
    QFile::remove(path);
    QFile::remove(backupPath(path));
}

} // namespace persist

namespace {
// "poker/stats.json": how Settings names a file of the data folder.
QString relativeName(const QString& path)
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).relativeFilePath(path);
}
} // namespace

StorageStatus* StorageStatus::instance()
{
    static StorageStatus* status = new StorageStatus;
    return status;
}

StorageStatus* StorageStatus::create(QQmlEngine*, QJSEngine*)
{
    StorageStatus* status = instance();
    QQmlEngine::setObjectOwnership(status, QQmlEngine::CppOwnership);
    return status;
}

StorageStatus::StorageStatus(QObject* parent)
    : QObject(parent)
{
    // Until something is saved in this run, show when the data was last written.
    const QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDirIterator it(root, {QStringLiteral("*.json")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info(it.next());
        if (persist::isSafetyFile(info.fileName()) || QDir(root).relativeFilePath(info.absoluteFilePath()).startsWith(QLatin1String("backups/")))
            continue;
        if (!lastSaved_.isValid() || info.lastModified() > lastSaved_)
            lastSaved_ = info.lastModified();
    }
}

QString StorageStatus::dataFolder() const
{
    return QDir::toNativeSeparators(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}

QString StorageStatus::lastSaved() const
{
    QMutexLocker lock(&mutex_);
    if (!lastSaved_.isValid())
        return {};
    const QDateTime local = lastSaved_.toLocalTime();
    if (local.date() == QDate::currentDate())
        return QStringLiteral("today at ") + local.toString(QStringLiteral("HH:mm"));
    return local.toString(QStringLiteral("d MMM yyyy, HH:mm"));
}

QString StorageStatus::lastSaveError() const
{
    QMutexLocker lock(&mutex_);
    // A file left untouched because it could not be read is already explained by readProblem().
    QHash<QString, QString> failures = failures_;
    for (const QString& file : keptUnreadable_)
        failures.remove(file);
    if (failures.isEmpty())
        return {};
    const QString file = failures.contains(lastFailedFile_) ? lastFailedFile_ : failures.begin().key();
    QString text = QStringLiteral("Could not save %1: %2.").arg(file, failures.value(file));
    if (failures.size() > 1)
        text += QStringLiteral(" %1 other file%2 also failed.").arg(failures.size() - 1).arg(failures.size() == 2 ? "" : "s");
    return text;
}

QString StorageStatus::readProblem() const
{
    QMutexLocker lock(&mutex_);
    return readProblems_.join(QLatin1Char(' '));
}

void StorageStatus::recordUnreadable(const QString& path, const QString& aside, bool kept)
{
    QString text;
    if (!aside.isEmpty())
        text = QStringLiteral("%1 could not be read, so it started empty; the old file was kept as %2 in the storage folder.")
                   .arg(relativeName(path), relativeName(aside));
    else if (kept)
        text = QStringLiteral("%1 could not be read; it was left untouched and is not saved over until it can be.")
                   .arg(relativeName(path));
    else
        text = QStringLiteral("%1 was empty, so it started empty.").arg(relativeName(path));
    {
        QMutexLocker lock(&mutex_);
        if (kept)
            keptUnreadable_.insert(relativeName(path));
        if (readProblems_.contains(text))
            return;
        readProblems_.append(text);
    }
    emit changed();
}

void StorageStatus::recordSuccess(const QString& path)
{
    {
        QMutexLocker lock(&mutex_);
        lastSaved_ = QDateTime::currentDateTime();
        failures_.remove(relativeName(path));
    }
    emit changed();
}

void StorageStatus::recordFailure(const QString& path, const QString& reason)
{
    {
        QMutexLocker lock(&mutex_);
        lastFailedFile_ = relativeName(path);
        failures_.insert(lastFailedFile_, reason);
    }
    emit changed();
}
