#include <QApplication>
#include <QStyleFactory>
#include "mainwindow.h"
#include "database.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Application metadata
    QApplication::setApplicationName("KnowledgeBase");
    QApplication::setOrganizationName("KnowledgeBase");
    QApplication::setApplicationVersion("1.0.0");

    // Use Fusion style for consistent cross-platform look
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    // Initialize database
    if (!Database::instance().initialize()) {
        qCritical() << "Failed to initialize database:" << Database::instance().lastError();
        return 1;
    }

    MainWindow window;
    window.show();

    return app.exec();
}
