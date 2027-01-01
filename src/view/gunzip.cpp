/// \file
/// \brief Implementación de la descompresión de gzip (RFC 1951 y 1952).

#include "gunzip.h"

#include <QList>

#include <array>

namespace mdgzip {

namespace {

constexpr int kMaxCodeLength = 15;

// Un código de Huffman canónico: cuántos hay de cada longitud y a qué símbolo va cada uno.
class Codes
{
public:
    // Falso si las longitudes dan más códigos de los que caben.
    bool build(const QList<int> &lengths)
    {
        m_counts.fill(0);
        for (const int length : lengths)
            ++m_counts.at(size_t(length));
        m_counts[0] = 0;
        int left = 1;
        std::array<int, kMaxCodeLength + 2> offsets{};
        for (size_t i = 1; i <= kMaxCodeLength; ++i) {
            left = left * 2 - m_counts.at(i);
            if (left < 0)
                return false;
            offsets.at(i + 1) = offsets.at(i) + m_counts.at(i);
        }
        m_symbols.fill(0, lengths.size());
        for (int symbol = 0; symbol < lengths.size(); ++symbol)
            if (const int length = lengths.at(symbol))
                m_symbols[offsets.at(size_t(length))++] = symbol;
        return true;
    }

    // -1 si lo que sigue no es ningún código.
    template<typename NextBit>
    int read(const NextBit &nextBit) const
    {
        int code = 0;
        int first = 0;
        int index = 0;
        for (size_t length = 1; length <= kMaxCodeLength; ++length) {
            code |= nextBit();
            const int count = m_counts.at(length);
            if (code - first < count)
                return m_symbols.at(index + code - first);
            index += count;
            first = (first + count) * 2;
            code *= 2;
        }
        return -1;
    }

private:
    std::array<int, kMaxCodeLength + 1> m_counts{};
    QList<int> m_symbols;
};

class Inflater
{
public:
    Inflater(const QByteArray &in, qsizetype at, qsizetype maxSize)
        : m_in(in), m_at(at), m_maxSize(maxSize) {}

    bool run()
    {
        bool last = false;
        while (!last && m_ok) {
            last = bits(1) == 1;
            const int type = bits(2);
            if (type == 0)
                stored();
            else if (type == 1)
                fixed();
            else if (type == 2)
                dynamic();
            else
                m_ok = false;
        }
        return m_ok;
    }
    QByteArray out() const { return m_out; }
    bool tooBig() const { return m_tooBig; }

private:
    int bits(int count)
    {
        int value = 0;
        for (int i = 0; i < count; ++i) {
            if (m_left == 0) {
                if (m_at >= m_in.size()) {
                    m_ok = false;
                    return 0;
                }
                m_byte = uchar(m_in.at(m_at++));
                m_left = 8;
            }
            value |= (m_byte & 1) << i;
            m_byte >>= 1;
            --m_left;
        }
        return value;
    }
    int symbol(const Codes &codes)
    {
        const int value = codes.read([this] { return bits(1); });
        m_ok = m_ok && value >= 0;
        return m_ok ? value : 0;
    }
    bool hasRoom(qsizetype size)
    {
        m_tooBig = m_tooBig || (m_ok && m_out.size() + size > m_maxSize);
        m_ok = m_ok && !m_tooBig;
        return m_ok;
    }

    void stored()
    {
        m_left = 0;  // empieza en un byte entero
        const int size = bits(16);
        const int check = bits(16);
        m_ok = m_ok && size == (~check & 0xffff) && m_at + size <= m_in.size();
        if (!hasRoom(size))
            return;
        m_out.append(m_in.constData() + m_at, size);
        m_at += size;
    }
    void fixed()
    {
        QList<int> lengths(288, 8);
        std::fill(lengths.begin() + 144, lengths.begin() + 256, 9);
        std::fill(lengths.begin() + 256, lengths.begin() + 280, 7);
        Codes literals;
        Codes distances;
        m_ok = literals.build(lengths) && distances.build(QList<int>(30, 5));
        compressed(literals, distances);
    }
    void dynamic()
    {
        static constexpr std::array<int, 19> order = {16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                                                      11, 4,  12, 3, 13, 2, 14, 1, 15};
        const int literalCount = bits(5) + 257;
        const int distanceCount = bits(5) + 1;
        const int lengthCount = bits(4) + 4;
        QList<int> lengths(19, 0);
        for (size_t i = 0; i < size_t(lengthCount); ++i)
            lengths[order.at(i)] = bits(3);
        Codes codes;
        m_ok = m_ok && codes.build(lengths);
        lengths.clear();
        while (m_ok && lengths.size() < literalCount + distanceCount) {
            const int value = symbol(codes);
            if (value < 16) {
                lengths << value;
                continue;
            }
            m_ok = m_ok && (value > 16 || !lengths.isEmpty());
            if (!m_ok)
                return;
            const int repeated = value == 16 ? lengths.constLast() : 0;
            const int times = value == 16 ? 3 + bits(2) : value == 17 ? 3 + bits(3) : 11 + bits(7);
            lengths.append(QList<int>(times, repeated));
        }
        Codes literals;
        Codes distances;
        m_ok = m_ok && lengths.size() == literalCount + distanceCount
               && literals.build(lengths.first(literalCount))
               && distances.build(lengths.sliced(literalCount));
        compressed(literals, distances);
    }
    void compressed(const Codes &literals, const Codes &distances)
    {
        while (m_ok) {
            const int value = symbol(literals);
            if (!m_ok || value == 256)
                return;
            if (value < 256) {
                if (hasRoom(1))
                    m_out.append(char(value));
                continue;
            }
            // Una copia de lo que ya ha salido: cuánto y desde qué distancia.
            if (value > 285) {
                m_ok = false;
                return;
            }
            const int step = value - 257;
            const int extra = step < 8 || step == 28 ? 0 : step / 4 - 1;
            const int length = step == 28 ? 258
                               : step < 8 ? step + 3
                                          : ((4 + step % 4) << extra) + 3 + bits(extra);
            const int code = symbol(distances);
            const int more = code < 4 ? 0 : code / 2 - 1;
            const int distance = code < 4 ? code + 1 : ((2 + code % 2) << more) + 1 + bits(more);
            m_ok = m_ok && code < 30 && distance <= m_out.size();
            if (!hasRoom(length))
                return;
            for (int i = 0; i < length; ++i)  // puede solaparse con lo que se va copiando
                m_out.append(m_out.at(m_out.size() - distance));
        }
    }

    const QByteArray &m_in;
    qsizetype m_at;
    qsizetype m_maxSize;
    QByteArray m_out;
    int m_byte = 0;
    int m_left = 0;
    bool m_tooBig = false;
    bool m_ok = true;
};

}  // namespace

bool isCompressed(const QByteArray &bytes)
{
    return bytes.startsWith("\x1f\x8b\x08");
}

QByteArray unpacked(const QByteArray &bytes, qsizetype maxSize)
{
    constexpr qsizetype kHeader = 10;
    if (!isCompressed(bytes) || bytes.size() < kHeader)
        return {};
    const int flags = uchar(bytes.at(3));
    qsizetype at = kHeader;
    if (flags & 4) {  // datos añadidos, con su tamaño delante
        if (at + 2 > bytes.size())
            return {};
        at += 2 + uchar(bytes.at(at)) + 256 * uchar(bytes.at(at + 1));
    }
    for (const int text : {8, 16})  // el nombre y el comentario acaban en un cero
        if (flags & text) {
            at = at < bytes.size() ? bytes.indexOf('\0', at) + 1 : 0;
            if (at == 0)
                return {};
        }
    if (flags & 2)
        at += 2;
    Inflater inflater(bytes, at, maxSize);
    return inflater.run() ? inflater.out() : QByteArray();
}

QByteArray inflated(const QByteArray &bytes, qsizetype maxSize, bool *tooBig)
{
    Inflater inflater(bytes, 0, maxSize);
    const bool ok = inflater.run();
    if (tooBig)
        *tooBig = inflater.tooBig();
    return ok ? inflater.out() : QByteArray();
}

}  // namespace mdgzip
