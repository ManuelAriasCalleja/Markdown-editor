#ifndef MEMO_H
#define MEMO_H

/// \file
/// \brief Lo último que ha calculado una función, para no repetirlo.

#include <QList>

/// \brief Los últimos resultados de una función pura de un texto.
///
/// Los pasos de la carga analizan cada uno su texto, pero casi todos lo dejan igual: sin esto, el
/// mismo análisis se hace una docena de veces. Una por hilo (`thread_local`).
template <typename Key, typename Value>
class Memo
{
public:
    /// \brief El resultado de `compute(key)`, guardado o recién hecho.
    template <typename Compute>
    Value operator()(const Key &key, const Compute &compute)
    {
        for (qsizetype i = 0; i < m_entries.size(); ++i)
            if (m_entries.at(i).key == key) {
                m_entries.move(i, 0);
                return m_entries.first().value;
            }
        const Value value = compute(key);  // antes de tocar la lista: puede usarla también
        m_entries.prepend(Entry{key, value});
        if (m_entries.size() > kSize)
            m_entries.removeLast();
        return value;
    }

private:
    struct Entry {
        Key key;
        Value value;
    };
    static constexpr qsizetype kSize = 3;
    QList<Entry> m_entries;
};

#endif  // MEMO_H
