#include "window.h"

#include <QApplication>
#include <QSurfaceFormat>

constexpr auto g_gl_major_version = 3;
constexpr auto g_gl_minor_version = 3;

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
    QApplication a(argc, argv);

    QSurfaceFormat format;
    format.setVersion(g_gl_major_version, g_gl_minor_version);
    format.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(format);

    Window window;
    window.resize(1140, 760);
    window.show();

    return a.exec();
}
