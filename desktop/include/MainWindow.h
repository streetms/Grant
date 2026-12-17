#pragma once

#include <QWidget>

#include <memory>

namespace Ui {
class MainWindow;
}

class MainWindow final : public QWidget {
    Q_OBJECT

public:
    MainWindow();
    ~MainWindow() override;

private:
    void chooseCsvFile();

    std::unique_ptr<Ui::MainWindow> ui;
};
