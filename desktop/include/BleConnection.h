#pragma once

#include "GrantSample.h"

#include <QBluetoothDeviceDiscoveryAgent>
#include <QObject>
#include <QTimer>

class QLowEnergyController;
class QLowEnergyService;

class BleConnection final : public QObject {
    Q_OBJECT

public:
    enum class State { Idle, Busy, Connected };

    explicit BleConnection(QObject* parent);
    void toggleConnection();

signals:
    void statusChanged(State state, const QString& message);
    void sampleReceived(const GrantSample& sample);

private:
    void handleScanFinished();
    void connectToDevice(const QBluetoothDeviceInfo& device);
    void subscribeToSamples(QLowEnergyService* service);
    void endConnection(const QString& message);
    void setStatus(State state, const QString& message);

    QBluetoothDeviceDiscoveryAgent discovery_;
    QTimer connectionTimeout_;
    QLowEnergyController* controller_ = nullptr;
    State state_ = State::Idle;
};
