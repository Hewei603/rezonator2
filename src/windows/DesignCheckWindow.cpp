#include "DesignCheckWindow.h"
#include "../core/Schema.h"
#include "../math/RoundTripCalculator.h"

#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>

DesignCheckWindow* DesignCheckWindow::create(Schema* schema)
{
    return new DesignCheckWindow(schema);
}

DesignCheckWindow::DesignCheckWindow(Schema* schema) : SchemaMdiChild(schema)
{
    setTitleAndIcon(tr("Design Checklist"), ":/toolbar/adjust");
    createContent();
    update();
}

DesignCheckWindow::~DesignCheckWindow()
{
}

void DesignCheckWindow::createContent()
{
    _table = new QTableWidget;
    _table->setColumnCount(3);
    _table->setHorizontalHeaderLabels({tr("Check"), tr("Status"), tr("Value")});
    _table->horizontalHeader()->setStretchLastSection(true);
    _table->verticalHeader()->setVisible(false);
    _table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    _table->setSelectionMode(QAbstractItemView::SingleSelection);

    auto layout = new QVBoxLayout;
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(_table);

    auto w = new QWidget;
    w->setLayout(layout);
    setContent(w);
}

void DesignCheckWindow::update()
{
    _table->setRowCount(0);
    checkStability();
    checkBeamSize();
    checkMirrorDamage();
}

void DesignCheckWindow::checkStability()
{
    auto stability = Calc::isStable(schema());

    int row = _table->rowCount();
    _table->insertRow(row);
    _table->setItem(row, 0, new QTableWidgetItem(tr("Cavity Stability")));

    bool stable = stability.T && stability.S;
    _table->setItem(row, 1, new QTableWidgetItem(stable ? tr("✓ OK") : tr("✗ FAIL")));
    _table->setItem(row, 2, new QTableWidgetItem(stable ? tr("Stable") : tr("Unstable")));

    if (stable)
        _table->item(row, 1)->setBackground(QColor(200, 255, 200));
    else
        _table->item(row, 1)->setBackground(QColor(255, 200, 200));
}

void DesignCheckWindow::checkBeamSize()
{
    int row = _table->rowCount();
    _table->insertRow(row);
    _table->setItem(row, 0, new QTableWidgetItem(tr("Beam Size")));
    _table->setItem(row, 1, new QTableWidgetItem(tr("— N/A")));
    _table->setItem(row, 2, new QTableWidgetItem(tr("Not implemented")));
}

void DesignCheckWindow::checkMirrorDamage()
{
    int row = _table->rowCount();
    _table->insertRow(row);
    _table->setItem(row, 0, new QTableWidgetItem(tr("Mirror Damage")));
    _table->setItem(row, 1, new QTableWidgetItem(tr("— N/A")));
    _table->setItem(row, 2, new QTableWidgetItem(tr("Not implemented")));
}
