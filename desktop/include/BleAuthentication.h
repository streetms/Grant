#pragma once

#include "GrantAuthProtocol.h"

#include <QLowEnergyCharacteristic>
#include <QObject>

class QLowEnergyService;

class BleAuthentication final : public QObject {
    Q_OBJECT

public:
    explicit BleAuthentication(QLowEnergyService* service);
    ~BleAuthentication() override;
    void start();

signals:
    void finished(bool success, const QString& error);

private:
    enum class Phase { Preparing, ReadingNonce, WritingNonce, WritingProof, ReadingProof, Finished };

    void discoverCharacteristics();
    void handleRead(const QLowEnergyCharacteristic& characteristic, const QByteArray& value);
    void handleWrite(const QLowEnergyCharacteristic& characteristic);
    QByteArray proof(grantAuthProtocol::Role role) const;
    void finish(const QString& error = {});
    void clearKey();

    QLowEnergyService* service_;
    QLowEnergyCharacteristic reader_;
    QLowEnergyCharacteristic writer_;
    QByteArray key_;
    grantAuthProtocol::Value instrumentNonce_{};
    grantAuthProtocol::Value applicationNonce_{};
    Phase phase_ = Phase::Preparing;
};

int storePrototypeKey();
