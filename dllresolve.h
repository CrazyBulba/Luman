#ifndef DLLRESOLVE_H
#define DLLRESOLVE_H

#include <QLibrary>
#include <QString>
#include <QStringList>

class DllResolve
{
public:
    bool load(const QString& path)
    {
        m_missing.clear();
        m_error.clear();
        m_lib.setFileName(path);
        if (!m_lib.load()) {
            m_error = m_lib.errorString();
            return false;
        }
        return true;
    }

    void unload()
    {
        if (m_lib.isLoaded())
            m_lib.unload();
        m_missing.clear();
    }

    bool isLoaded() const { return m_lib.isLoaded(); }
    QString errorString() const { return m_error; }
    const QStringList& missingSymbols() const { return m_missing; }
    bool hasMissingSymbols() const { return !m_missing.isEmpty(); }

    template<typename Fn>
    Fn required(const char* symbolName)
    {
        const auto fn = reinterpret_cast<Fn>(m_lib.resolve(symbolName));
        if (!fn)
            m_missing.append(QString::fromLatin1(symbolName));
        return fn;
    }

    template<typename Fn>
    Fn optional(const char* symbolName)
    {
        return reinterpret_cast<Fn>(m_lib.resolve(symbolName));
    }

private:
    QLibrary m_lib;
    QString m_error;
    QStringList m_missing;
};

#endif // DLLRESOLVE_H
