#include "MainWindow.h"
#include "BleConnection.h"
#include "ui_MainWindow.h"

#include <QDir>
#include <QFileDialog>
#include <QStandardPaths>

MainWindow::MainWindow()
    : ui(std::make_unique<Ui::MainWindow>())
{
    ui->setupUi(this);

    auto* ble = new BleConnection(this);
    connect(ui->connectButton, &QPushButton::clicked, ble, &BleConnection::toggleConnection);
    connect(ble, &BleConnection::statusChanged, this, [this](BleConnection::State state, const QString& message) {
        ui->connectionStatus->setText(message);
        ui->connectButton->setEnabled(state != BleConnection::State::Busy);
        ui->connectButton->setText(state == BleConnection::State::Connected
            ? tr("Отключиться")
            : tr("Подключиться по BLE"));
        if (state == BleConnection::State::Idle) {
            ui->axisXValue->setText(QStringLiteral("—"));
            ui->axisYValue->setText(QStringLiteral("—"));
            ui->axisZValue->setText(QStringLiteral("—"));
            ui->timestamp->setText(tr("Метка времени прибора, мкс: —"));
        }
    });
    connect(ble, &BleConnection::sampleReceived, this, [this](const GrantSample& sample) {
        ui->axisXValue->setNum(sample.x);
        ui->axisYValue->setNum(sample.y);
        ui->axisZValue->setNum(sample.z);
        ui->timestamp->setText(tr("Метка времени прибора, мкс: %1").arg(sample.timeUs));
    });

    connect(ui->chooseFileButton, &QPushButton::clicked, this, &MainWindow::chooseCsvFile);
}

MainWindow::~MainWindow() = default;

void MainWindow::chooseCsvFile()
{
    QFileDialog dialog(this, tr("Выбрать файл для записи"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setNameFilter(tr("CSV (*.csv)"));
    dialog.setDefaultSuffix(QStringLiteral("csv"));
    dialog.setOption(QFileDialog::DontConfirmOverwrite);

    const QString currentPath = ui->csvPath->text();
    const QDir documents(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    dialog.selectFile(currentPath.isEmpty()
        ? documents.filePath(QStringLiteral("grant-acceleration.csv"))
        : currentPath);

    if (dialog.exec() == QDialog::Accepted) {
        ui->csvPath->setText(QDir::toNativeSeparators(dialog.selectedFiles().constFirst()));
    }
}
