#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    Ui::MainWindow *ui;
    QString currentFilePath;
    bool isModified = false;
    QLabel* label;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void saveToFile(const QString& filePath);
    void markModified();
    void updateWindowTitle();
    void setupEmptyTable();

    QString escapeCsvField(const QString& value);
    QStringList parseCsvLine(const QString& line);

private slots:
    void onNew();
    void onOpen();
    void onSave();
    void onSaveAs();
    void onExit();
    void onItemChanged();

    void onInsertRow();
    void onRemoveRow();
    void onInsertColumn();
    void onRemoveColumn();

private:
    void updateStatusBar();
};
#endif // MAINWINDOW_H


//QTableWidget / QTableView (표 데이터)
//CSV 파싱
//Model-View 패턴 기초
//행/열 조작
//데이터 검증