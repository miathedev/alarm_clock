// AlarmListModel.hpp: list model of all alarms for QML views.
#pragma once

#include "Alarm.hpp"

#include <QAbstractListModel>

class AlarmService;

/**
 * Read-only list model on top of AlarmService (one row per stored alarm).
 *
 * Role "alarm" delivers the Alarm gadget (id, weekdaysUtc, timeUtc, label,
 * enabled, soundSource). The model resets whenever the service reports
 * alarmsChanged, so a ListView always shows the stored state.
 */
class AlarmListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role
    {
        AlarmRole = Qt::UserRole + 1
    };

    explicit AlarmListModel(AlarmService *service, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    void reload();

    AlarmService *m_service;
    QList<Alarm> m_alarms;
};
