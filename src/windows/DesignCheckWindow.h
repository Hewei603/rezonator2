#ifndef DESIGN_CHECK_WINDOW_H
#define DESIGN_CHECK_WINDOW_H

#include "../windows/SchemaWindows.h"
#include <QWidget>

class QTableWidget;

class DesignCheckWindow : public SchemaMdiChild
{
    Q_OBJECT

public:
    static DesignCheckWindow* create(Schema* schema);
    ~DesignCheckWindow() override;

    QList<QMenu*> menus() override { return {}; }
    QString helpTopic() const override { return "design_check.html"; }

    void recalcRequired(Schema*) override { update(); }

public slots:
    void update();

private:
    explicit DesignCheckWindow(Schema* schema);
    QTableWidget* _table;
    void createContent();
    void checkStability();
    void checkBeamSize();
    void checkMirrorDamage();
};

#endif // DESIGN_CHECK_WINDOW_H
