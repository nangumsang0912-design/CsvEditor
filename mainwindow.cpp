#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->actionNew, &QAction::triggered, this, &MainWindow::onNew);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::onOpen);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::onSave);
    connect(ui->actionSaveAs, &QAction::triggered, this, &MainWindow::onSaveAs);
    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::onExit);
    connect(ui->tableWidget, &QTableWidget::itemChanged, this, &MainWindow::onItemChanged);

    connect(ui->actionInsertRow, &QAction::triggered, this, &MainWindow::onInsertRow);
    connect(ui->actionRemoveRow, &QAction::triggered, this, &MainWindow::onRemoveRow);
    connect(ui->actionInsertColumn, &QAction::triggered, this, &MainWindow::onInsertColumn);
    connect(ui->actionRemoveColumn, &QAction::triggered, this, &MainWindow::onRemoveColumn);

    setupEmptyTable();
    label = new QLabel(this);
    statusBar()->addPermanentWidget(label);
    updateStatusBar();
    updateWindowTitle();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // 편집 중인 셀이 있으면 먼저 확정시킴
    if (QApplication::focusWidget())
        QApplication::focusWidget()->clearFocus();

    if (isModified)
    {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "저장 확인",
            "저장되지 않은 변경사항이 있습니다. 저장하시겠습니까?",
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
        );

        if (reply == QMessageBox::Yes)
        {
            onSave();
            event->accept();
        }
        else if (reply == QMessageBox::No)
        {
            event->accept();
        }
        else
        {
            event->ignore();
        }
    }
    else
    {
        event->accept();
    }
}

void MainWindow::saveToFile(const QString &filePath)
{
    // 편집 중인 셀이 있으면 먼저 확정시킴
    if (QApplication::focusWidget())
        QApplication::focusWidget()->clearFocus();

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "저장 실패", "파일을 열 수 없습니다.");
        return;
    }

    QTextStream out(&file);

    int rowCount = ui->tableWidget->rowCount();
    int colCount = ui->tableWidget->columnCount();

    QStringList headerCells;
    for (int col = 0; col < colCount; col++)
    {
        QTableWidgetItem* headerItem = ui->tableWidget->horizontalHeaderItem(col);
        QString header = headerItem ? headerItem->text() : "";
        header = escapeCsvField(header);
        headerCells << header;
    }
    out << headerCells.join(",") << "\n";

    for (int row = 0; row < rowCount; row++)
    {
        QStringList cells;
        for (int col = 0; col < colCount; col++)
        {
            QTableWidgetItem* item = ui->tableWidget->item(row, col);
            QString text = item ? item->text() : "";
            text = escapeCsvField(text);
            cells << text;
        }

        out << cells.join(",") << "\n";
    }

    file.close();

    currentFilePath = filePath;
    isModified = false;
    updateWindowTitle();
}

void MainWindow::markModified()
{
    if (isModified)
        return;

    isModified = true;
    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    QString title = currentFilePath.isEmpty() ? "제목없음" : currentFilePath;
    if (isModified)
    {
        title += " *";
    }
    setWindowTitle(title);
}

void MainWindow::setupEmptyTable()
{
    ui->tableWidget->setRowCount(1);
    ui->tableWidget->setColumnCount(1);
}

QString MainWindow::escapeCsvField(const QString& value)
{
    QString result = value;
    bool needsQuoting = result.contains(',') || result.contains('"');
    if (result.contains('"'))
        result.replace("\"", "\"\"");
    if (needsQuoting)
        result = '"' + result + '"';

    return result;
}

QStringList MainWindow::parseCsvLine(const QString &line)
{
    QStringList fields;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); i++)
    {
        QChar ch = line[i];

        if (inQuotes)
        {
            if (ch == '"')
            {
                if (i + 1 < line.size() && line[i + 1] == '"')
                {
                    current += '"';
                    ++i;
                }
                else
                {
                    inQuotes = false;
                }
            }
            else
            {
                current += ch;
            }
        }
        else
        {
            if (ch == '"')
            {
                inQuotes = true;
            }
            else if (ch == ',')
            {
                fields.append(current);
                current.clear();
            }
            else
            {
                current += ch;
            }
        }
    }

    fields.append(current);
    return fields;
}

void MainWindow::onNew()
{
    ui->tableWidget->clear();
    setupEmptyTable();
    currentFilePath.clear();
    isModified = false;
    updateWindowTitle();
    updateStatusBar();
}

void MainWindow::onOpen()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "CSV 파일 열기",
        "",
        "CSV Files (*.csv);;All Files (*)"
    );

    if (filePath.isEmpty())
        return;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "열기 실패", "파일을 열 수 없습니다.");
        return;
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    // CSV 파싱 시작
    QStringList lines = content.split("\n");

    // 빈 줄 제거 (파일 끝의 빈 줄 등)
    while (!lines.isEmpty() && lines.last().isEmpty())
        lines.removeLast();

    if (lines.isEmpty())
        return;

    // 행 개수 설정
    ui->tableWidget->setRowCount(lines.size() - 1);

    // 첫 줄로 열 개수 파악
    //QStringList firstRow = lines[0].split(",");
    //ui->tableWidget->setColumnCount(firstRow.size());

    // 첫 줄로 파싱해서 테이블 채우기
    //for (int row = 0; row < lines.size(); row++)
    //{
    //    QStringList cells = lines[row].split(",");
    //    for (int col = 0; col < cells.size(); col++)
    //    {
    //        ui->tableWidget->setItem(row, col, new QTableWidgetItem(cells[col]));
    //    }
    //}

    QStringList header = parseCsvLine(lines[0]);
    ui->tableWidget->setColumnCount(header.size());
    ui->tableWidget->setHorizontalHeaderLabels(header);

    for (int row = 1; row < lines.size(); row++)
    {
        QStringList cells = parseCsvLine(lines[row]);
        for (int col = 0; col < cells.size(); col++)
        {
            ui->tableWidget->setItem(row - 1, col, new QTableWidgetItem(cells[col]));
        }
    }


    currentFilePath = filePath;
    isModified = false;
    updateWindowTitle();
    updateStatusBar();
}

void MainWindow::onSave()
{
    if (currentFilePath.isEmpty())
    {
        onSaveAs();
    }
    else
    {
        saveToFile(currentFilePath);
    }
}

void MainWindow::onSaveAs()
{
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "CSV 파일 저장",
        "",
        "CSV Files (*.csv);;All Files (*)"
    );

    if (filePath.isEmpty())
        return;

    saveToFile(filePath);
}

void MainWindow::onExit()
{
    close();
}

void MainWindow::onItemChanged()
{
    markModified();
}

void MainWindow::onInsertRow()
{
    ui->tableWidget->insertRow(ui->tableWidget->currentRow() + 1);

    markModified();
    updateStatusBar();
}

void MainWindow::onRemoveRow()
{
    int row = ui->tableWidget->currentRow();
    if (row == -1)
        return;

    if (ui->tableWidget->rowCount() == 1)
        return;

    ui->tableWidget->removeRow(row);

    markModified();
    updateStatusBar();
}

void MainWindow::onInsertColumn()
{
    ui->tableWidget->insertColumn(ui->tableWidget->currentColumn() + 1);

    markModified();
    updateStatusBar();
}

void MainWindow::onRemoveColumn()
{
    int col = ui->tableWidget->currentColumn();
    if (col == -1)
        return;

    if (ui->tableWidget->columnCount() == 1)
        return;

    ui->tableWidget->removeColumn(col);

    markModified();
    updateStatusBar();
}

void MainWindow::updateStatusBar()
{
    int row = ui->tableWidget->rowCount();
    int col = ui->tableWidget->columnCount();
    QString statusMessage = QString("행%1개, 열%2개").arg(row).arg(col);
    label->setText(statusMessage);
}
