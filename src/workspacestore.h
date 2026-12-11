#ifndef WORKSPACESTORE_H
#define WORKSPACESTORE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <algorithm>
#include <cmath>

class WorkspaceStore : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList workspaces READ workspaces NOTIFY workspacesChanged)
public:
    explicit WorkspaceStore(QObject *parent = nullptr) : QObject(parent) {}
    QVariantList workspaces() const { return m_items; }

    Q_INVOKABLE int add(const QVariantList &a, const QVariantList &b) {
        // Bounding box corners
        double latA = a.value(0).toDouble(), lonA = a.value(1).toDouble();
        double latB = b.value(0).toDouble(), lonB = b.value(1).toDouble();

        double south = std::min(latA, latB), north = std::max(latA, latB);
        double west  = std::min(lonA, lonB), east  = std::max(lonA, lonB);

        // Each side is 1-30 km
        double midLat   = (south + north) / 2.0;
        double widthKm  = haversineKm(midLat, west, midLat, east); // west-east, at the middle latitude
        double heightKm = haversineKm(south, west, north, west);   // south-north
        if (widthKm  < kMinSideKm || widthKm  > kMaxSideKm) return -1;
        if (heightKm < kMinSideKm || heightKm > kMaxSideKm) return -1;

        QVariantMap ws;
        int id      = m_nextId;
        ws["sw"]    = QVariantMap{{"lat", south}, {"lon", west}};
        ws["ne"]    = QVariantMap{{"lat", north}, {"lon", east}};
        ws["id"]    = id;
        ws["name"]  = "WS" + QString::number(id);
        ws["shown"] = visibleCount() < kMaxVisible;
        ws["color"] = "#C46F6A";

        m_items.append(ws);
        m_nextId++;

        emit workspacesChanged();
        return id;
    }

    Q_INVOKABLE bool setShown(int id, bool shown) {
        int i = indexOf(id);
        if (i < 0) return false;

        QVariantMap ws = m_items[i].toMap();
        if (ws.value("shown").toBool() == shown) return true; // if setting already shown ws to shown
        if (shown && visibleCount() >= kMaxVisible) return false;

        ws["shown"] = shown;
        m_items[i] = ws;
        emit workspacesChanged();
        return true;
    }

    Q_INVOKABLE void setColor(int id, const QString &color) {
        int i = indexOf(id);
        if (i < 0) return;
        QVariantMap ws = m_items[i].toMap();
        ws["color"] = color;
        m_items[i] = ws;
        emit workspacesChanged();
    }

    Q_INVOKABLE void rename(int id, const QString &name) {
        int i = indexOf(id);
        if (i < 0) return;
        QVariantMap ws = m_items[i].toMap();
        ws["name"] = name;
        m_items[i] = ws;
        emit workspacesChanged();
    }

    Q_INVOKABLE void remove(int id) {
        int i = indexOf(id);
        if (i < 0) return;
        m_items.removeAt(i);
        emit workspacesChanged();
        emit workspaceRemoved(id);
    }

signals:
    void workspacesChanged();
    void workspaceRemoved(int id);

private:
    QVariantList m_items;
    int m_nextId = 1;

    static constexpr int kMaxVisible = 2;
    static constexpr double kMinSideKm = 1.0;
    static constexpr double kMaxSideKm = 30.0;

    // Distance between two points, in km
    static double haversineKm(double lat1, double lon1, double lat2, double lon2) {
        constexpr double R = 6371.0; // mean Earth radius, km
        constexpr double toRad = M_PI / 180.0;
        double dLat = (lat2 - lat1) * toRad;
        double dLon = (lon2 - lon1) * toRad;
        double h = std::sin(dLat / 2) * std::sin(dLat / 2)
                 + std::cos(lat1 * toRad) * std::cos(lat2 * toRad)
                 * std::sin(dLon / 2) * std::sin(dLon / 2);
        return 2.0 * R * std::asin(std::sqrt(h));
    }

    int indexOf(int id) const {
        for (int i = 0; i < m_items.size(); i++)
            if (m_items[i].toMap().value("id").toInt() == id)
                return i;
        return -1; // not found
    }

    int visibleCount() const {
        int count = 0;
        for (int j = 0; j < m_items.size(); j++)
            if (m_items[j].toMap().value("shown").toBool())
                count++;
        return count;
    }
};

#endif
