#include "BleAuthentication.h"

#include <QCoreApplication>
#include <QFile>
#include <QLowEnergyService>
#include <qt6keychain/keychain.h>

#include <openssl/crypto.h>
#include <openssl/rand.h>
#include <QMessageAuthenticationCode>

#include <cstdio>
#include <cstring>

namespace {

const QBluetoothUuid authReadUuid{QUuid{QStringLiteral("9b653a6c-af19-491c-8412-430499345398")}};
const QBluetoothUuid authWriteUuid{QUuid{QStringLiteral("9b653a6c-af19-491c-8412-430499345399")}};
const auto walletService = QStringLiteral("Grant");
const auto walletKey = QStringLiteral("prototype-ble-key");

} // namespace

BleAuthentication::BleAuthentication(QLowEnergyService* service)
    : QObject(service), service_(service)
{
    connect(service_, &QLowEnergyService::characteristicRead, this, &BleAuthentication::handleRead);
    connect(service_, &QLowEnergyService::characteristicWritten, this, &BleAuthentication::handleWrite);
    connect(service_, &QLowEnergyService::errorOccurred, this, [this] {
        finish(tr("Прибор отклонил проверку подлинности"));
    });
}

BleAuthentication::~BleAuthentication()
{
    clearKey();
}

void BleAuthentication::start()
{
    auto* job = new QKeychain::ReadPasswordJob(walletService, this);
    job->setKey(walletKey);
    job->setInsecureFallback(false);
    connect(job, &QKeychain::Job::finished, this, [this, job] {
        key_ = job->binaryData();
        if (job->error() || key_.size() != grantAuthProtocol::keySize) {
            finish(tr("Ключ прибора Grant недоступен в хранилище ОС"));
            return;
        }

        connect(service_, &QLowEnergyService::stateChanged, this, [this](QLowEnergyService::ServiceState state) {
            if (state == QLowEnergyService::RemoteServiceDiscovered) {
                discoverCharacteristics();
            }
        });
        service_->discoverDetails(QLowEnergyService::SkipValueDiscovery);
    });
    job->start();
}

void BleAuthentication::discoverCharacteristics()
{
    reader_ = service_->characteristic(authReadUuid);
    writer_ = service_->characteristic(authWriteUuid);
    if (!reader_.isValid() || !writer_.isValid()) {
        finish(tr("Прошивка прибора не поддерживает проверку подлинности"));
        return;
    }

    phase_ = Phase::ReadingNonce;
    service_->readCharacteristic(reader_);
}

void BleAuthentication::handleRead(const QLowEnergyCharacteristic& characteristic, const QByteArray& value)
{
    if (characteristic != reader_ || (phase_ != Phase::ReadingNonce && phase_ != Phase::ReadingProof)) {
        return;
    }
    if (value.size() != grantAuthProtocol::valueSize) {
        finish(tr("Прибор вернул неверный формат ответа"));
        return;
    }

    if (phase_ == Phase::ReadingProof) {
        const auto expected = proof(grantAuthProtocol::Role::Instrument);
        const bool valid = CRYPTO_memcmp(value.constData(), expected.constData(), grantAuthProtocol::valueSize) == 0;
        finish(valid ? QString{} : tr("Подлинность прибора Grant не подтверждена"));
        return;
    }

    std::memcpy(instrumentNonce_.data(), value.constData(), instrumentNonce_.size());
    if (RAND_bytes(applicationNonce_.data(), applicationNonce_.size()) != 1) {
        finish(tr("Не удалось создать случайное число для проверки"));
        return;
    }

    phase_ = Phase::WritingNonce;
    service_->writeCharacteristic(writer_, QByteArray(
        reinterpret_cast<const char*>(applicationNonce_.data()), applicationNonce_.size()));
}

void BleAuthentication::handleWrite(const QLowEnergyCharacteristic& characteristic)
{
    if (characteristic != writer_) {
        return;
    }

    if (phase_ == Phase::WritingNonce) {
        phase_ = Phase::WritingProof;
        service_->writeCharacteristic(writer_, proof(grantAuthProtocol::Role::Application));
    } else if (phase_ == Phase::WritingProof) {
        phase_ = Phase::ReadingProof;
        service_->readCharacteristic(reader_);
    }
}

QByteArray BleAuthentication::proof(grantAuthProtocol::Role role) const
{
    const auto message = grantAuthProtocol::message(role, instrumentNonce_, applicationNonce_);
    const QByteArrayView data{reinterpret_cast<const char*>(message.data()), message.size()};
    return QMessageAuthenticationCode::hash(data, key_, QCryptographicHash::Sha256)
        .first(grantAuthProtocol::valueSize);
}

void BleAuthentication::finish(const QString& error)
{
    if (phase_ == Phase::Finished) {
        return;
    }
    phase_ = Phase::Finished;
    clearKey();
    emit finished(error.isEmpty(), error);
}

void BleAuthentication::clearKey()
{
    if (!key_.isEmpty()) {
        OPENSSL_cleanse(key_.data(), key_.size());
        key_.clear();
    }
}

int storePrototypeKey()
{
    QFile input;
    if (!input.open(stdin, QIODevice::ReadOnly)) {
        return 1;
    }
    const QByteArray key = input.read(grantAuthProtocol::keySize + 1);
    if (key.size() != grantAuthProtocol::keySize) {
        std::fputs("Expected exactly 32 raw key bytes on standard input.\n", stderr);
        return 1;
    }

    auto* job = new QKeychain::WritePasswordJob(walletService, QCoreApplication::instance());
    job->setKey(walletKey);
    job->setInsecureFallback(false);
    job->setBinaryData(key);
    QObject::connect(job, &QKeychain::Job::finished, QCoreApplication::instance(), [](QKeychain::Job* completed) {
        if (completed->error()) {
            std::fputs("Failed to store the Grant key in the system wallet.\n", stderr);
        }
        QCoreApplication::exit(completed->error() ? 1 : 0);
    });
    job->start();
    return QCoreApplication::exec();
}
