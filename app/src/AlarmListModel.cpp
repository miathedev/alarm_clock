// AlarmListModel.cpp: list model of all alarms for QML views (implementation).
#include "AlarmListModel.hpp"

#include "AlarmService.hpp"

AlarmListModel::AlarmListModel(AlarmService *service, QObject *parent)
    : QAbstractListModel(parent), m_service(service), m_alarms(service->getAlarms())
{
    connect(service, &AlarmService::alarmsChanged, this, &AlarmListModel::reload);
}

int AlarmListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_alarms.size());
}

QVariant AlarmListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_alarms.size() || role != AlarmRole)
        return {};
    return QVariant::fromValue(m_alarms.at(index.row()));
}

QHash<int, QByteArray> AlarmListModel::roleNames() const
{
    return {{AlarmRole, "alarm"}};
}

void AlarmListModel::reload()
{
    beginResetModel();
    m_alarms = m_service->getAlarms();
    endResetModel();
}
