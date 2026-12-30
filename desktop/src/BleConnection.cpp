#include "BleConnection.h"
#include "BleAuthentication.h"

#include <QBluetoothDeviceInfo>
#include <QBluetoothUuid>
#include <QLowEnergyController>
#include <QLowEnergyService>

#include <chrono>
#include <cstring>

namespace {

// The peripheral advertises this UUID and exposes the corresponding GATT service.
const QBluetoothUuid grantServiceUuid{QUuid{QStringLiteral("9b653a6c-af19-491c-8412-430499345397")}};
const QBluetoothUuid sampleUuid{QUuid::fromString(QLatin1StringView{GrantSample::uuid})};

} // namespace

BleConnection::BleConnection(QObject* parent)
    : QObject(parent)
{
    discovery_.setLowEnergyDiscoveryTimeout(5000);
    connect(&discovery_, &QBluetoothDeviceDiscoveryAgent::finished, this, &BleConnection::handleScanFinished);
    connect(&discovery_, &QBluetoothDeviceDiscoveryAgent::errorOccurred, this, [this] {
        setStatus(State::Idle, tr("Ошибка поиска BLE: %1").arg(discovery_.errorString()));
    });

    connectionTimeout_.setSingleShot(true);
    connectionTimeout_.setInterval(std::chrono::seconds{12});
    connect(&connectionTimeout_, &QTimer::timeout, this, [this] {
        endConnection(tr("Прибор Grant не ответил вовремя"));
    });
}

void BleConnection::toggleConnection()
{
    switch (state_) {
    case State::Idle:
        setStatus(State::Busy, tr("Поиск прибора Grant…"));
        discovery_.start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
        break;
    case State::Connected:
        endConnection(tr("Прибор отключён"));
        break;
    case State::Busy:
        break;
    }
}

void BleConnection::handleScanFinished()
{
    QBluetoothDeviceInfo found;
    const auto devices = discovery_.discoveredDevices();
    for (const auto& device : devices) {
        if (!device.coreConfigurations().testFlag(QBluetoothDeviceInfo::LowEnergyCoreConfiguration)
            || !device.serviceUuids().contains(grantServiceUuid)) {
            continue;
        }

        if (found.isValid()) {
            setStatus(State::Idle, tr("Найдено несколько приборов Grant. Оставьте включённым один."));
            return;
        }
        found = device;
    }

    if (found.isValid()) {
        connectToDevice(found);
    } else {
        setStatus(State::Idle, tr("Прибор Grant не найден"));
    }
}

void BleConnection::connectToDevice(const QBluetoothDeviceInfo& device)
{
    controller_ = QLowEnergyController::createCentral(device, this);
    connect(controller_, &QLowEnergyController::connected, controller_, &QLowEnergyController::discoverServices);
    connect(controller_, &QLowEnergyController::discoveryFinished, this, [this] {
        auto* service = controller_->createServiceObject(grantServiceUuid, controller_);
        if (!service) {
            endConnection(tr("На приборе отсутствует сервис Grant"));
            return;
        }

        auto* authentication = new BleAuthentication(service);
        connect(authentication, &BleAuthentication::finished, this,
            [this, controller = controller_, service](bool success, const QString& error) {
                if (controller != controller_) {
                    return;
                }
                if (!success) {
                    endConnection(error);
                    return;
                }
                subscribeToSamples(service);
            });
        setStatus(State::Busy, tr("Проверка подлинности прибора Grant…"));
        connectionTimeout_.start();
        authentication->start();
    });
    connect(controller_, &QLowEnergyController::errorOccurred, this, [this] {
        endConnection(tr("Ошибка соединения BLE: %1").arg(controller_->errorString()));
    });
    connect(controller_, &QLowEnergyController::disconnected, this, [this] {
        endConnection(tr("Соединение с прибором потеряно"));
    });

    setStatus(State::Busy, tr("Подключение к прибору Grant…"));
    connectionTimeout_.start();
    controller_->connectToDevice();
}

void BleConnection::subscribeToSamples(QLowEnergyService* service)
{
    const auto sample = service->characteristic(sampleUuid);
    const auto cccd = sample.clientCharacteristicConfiguration();
    if (!cccd.isValid()) {
        endConnection(tr("Прибор не поддерживает передачу ускорения"));
        return;
    }

    connect(service, &QLowEnergyService::characteristicChanged, this,
        [this, controller = controller_, sample](const QLowEnergyCharacteristic& source, const QByteArray& bytes) {
            if (controller != controller_ || source != sample || bytes.size() != GrantSample::wireSize) {
                return;
            }
            GrantSample reading{};
            std::memcpy(&reading, bytes.constData(), GrantSample::wireSize);
            emit sampleReceived(reading);
        });
    connect(service, &QLowEnergyService::descriptorWritten, this,
        [this, controller = controller_, cccd](const QLowEnergyDescriptor& descriptor, const QByteArray& value) {
            if (controller == controller_ && descriptor == cccd && value == QLowEnergyCharacteristic::CCCDEnableNotification) {
                connectionTimeout_.stop();
                setStatus(State::Connected, tr("Прибор Grant подключён"));
            }
        });
    setStatus(State::Busy, tr("Подписка на измерения…"));
    service->writeDescriptor(cccd, QLowEnergyCharacteristic::CCCDEnableNotification);
}

void BleConnection::endConnection(const QString& message)
{
    connectionTimeout_.stop();
    auto* controller = controller_;
    controller_ = nullptr;
    QObject::disconnect(controller, nullptr, this, nullptr);
    controller->disconnectFromDevice();
    controller->deleteLater();

    setStatus(State::Idle, message);
}

void BleConnection::setStatus(State state, const QString& message)
{
    state_ = state;
    emit statusChanged(state_, message);
}
