#include "window.h"
#include "model.h"
#include <QFormLayout>
#include <QLabel>
#include <QRadioButton>
#include <QSlider>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QtMath>

static int movementKey(int key)
{
    switch (key) {
    case Qt::Key_W: case u'Ц': case u'ц': return Qt::Key_W;
    case Qt::Key_A: case u'Ф': case u'ф': return Qt::Key_A;
    case Qt::Key_S: case u'Ы': case u'ы': return Qt::Key_S;
    case Qt::Key_D: case u'В': case u'в': return Qt::Key_D;
    default: return 0;
    }
}

Window::Window()
{
    setFocusPolicy(Qt::StrongFocus);

    auto *fps = new QLabel("FPS: 0", this);
    fps->setStyleSheet("color: white;");
    fps->setAttribute(Qt::WA_TransparentForMouseEvents);
    fps->adjustSize();
    connect(this, &Window::fpsUpdated, fps, [fps](double value) {
        fps->setText(QString("FPS: %1").arg(qRound(value)));
        fps->adjustSize();
    });

    auto *overlay = new QWidget(this);
    overlay->setAttribute(Qt::WA_StyledBackground);
    overlay->setAttribute(Qt::WA_NoMousePropagation);
    overlay->setStyleSheet("QWidget { background: rgba(0, 0, 0, 140); color: white; }"
                          "QLabel, QRadioButton { background: transparent; }");
    auto *layout = new QVBoxLayout(overlay);
    auto *toggle = new QToolButton;
    toggle->setText("Модель и освещение");
    toggle->setCheckable(true);
    toggle->setChecked(true);
    toggle->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(toggle);

    auto *panel = new QWidget;
    layout->addWidget(panel);
    auto *form = new QFormLayout(panel);
    auto control = [&](const QString &name, int &value, int low, int high, bool hundredths = false) {
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setFocusPolicy(Qt::NoFocus);
        slider->setRange(low, high);
        slider->setValue(value);
        slider->setMinimumWidth(110);
        auto format = [hundredths](int v) {
            return hundredths ? QString::number(v / 100.0, 'f', 2) : QString::number(v);
        };
        auto *number = new QLabel(format(value));
        number->setMinimumWidth(35);
        auto *row = new QHBoxLayout;
        row->addWidget(slider);
        row->addWidget(number);
        form->addRow(name, row);
        connect(slider, &QSlider::valueChanged, this, [&value, number, format](int v) {
            value = v;
            number->setText(format(v));
        });
    };
    control("Морфинг, %", morph, 0, 100);
    control("Блеск Фонга", shininess, 1, 256);

    auto *choices = new QHBoxLayout;
    form->addRow(choices);
    auto *pages = new QStackedWidget;
    form->addRow(pages);
    auto add_page = [&] {
        auto *page = new QWidget;
        pages->addWidget(page);
        form = new QFormLayout(page);
        form->setContentsMargins(0, 0, 0, 0);
        return page;
    };
    auto *directional_page = add_page();
    control("Интенсивность, %", directional_intensity, 0, 200);
    control("Азимут, °", azimuth, -180, 180);
    control("Возвышение, °", elevation, -90, 90);
    auto *spot_page = add_page();
    control("Интенсивность, %", spot_intensity, 0, 300);
    control("Радиус пятна, ед.", spot_radius, 1, 300, true);
    control("Переход, % радиуса", transition_percent, 0, 100);

    auto add_mode = [&](const QString &name, Lighting mode) {
        auto *button = new QRadioButton(name, panel);
        button->setFocusPolicy(Qt::NoFocus);
        choices->addWidget(button);
        connect(button, &QRadioButton::toggled, this, [=](bool checked) {
            if (!checked)
                return;
            lighting = mode;
            pages->setCurrentWidget(mode == Lighting::Directional ? directional_page : spot_page);
        });
        button->setChecked(mode == lighting);
    };
    add_mode("Направленный", Lighting::Directional);
    add_mode("Прожектор", Lighting::Spot);
    connect(toggle, &QToolButton::toggled, this, [overlay, panel](bool visible) {
        panel->setVisible(visible);
        overlay->adjustSize();
    });
    overlay->adjustSize();
    overlay->move(0, 20);
}

void Window::keyPressEvent(QKeyEvent *event)
{
    const int key = movementKey(event->key());
    if (!key || event->isAutoRepeat())
        return;
    if (keys.isEmpty())
        timer.start();
    keys.insert(key);
}

void Window::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat())
        keys.remove(movementKey(event->key()));
}

void Window::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || childAt(event->pos()))
        return;
    setFocus();
    last_mouse = event->pos();
    rotating = true;
}

void Window::mouseMoveEvent(QMouseEvent *event)
{
    if (!rotating || !(event->buttons() & Qt::LeftButton))
        return;
    const QPoint delta = event->pos() - last_mouse;
    last_mouse = event->pos();
    yaw += delta.x() * 0.22f;
    pitch = qBound(-89.f, pitch - delta.y() * 0.22f, 89.f);
}

void Window::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        rotating = false;
}

void Window::focusOutEvent(QFocusEvent *event)
{
    keys.clear();
    rotating = false;
    OpenGLWidget::focusOutEvent(event);
}

QMatrix4x4 Window::cameraView()
{
    const float x = qDegreesToRadians(pitch), y = qDegreesToRadians(yaw);
    const QVector3D camera_front(sin(y) * cos(x), sin(x), -cos(y) * cos(x));
    const QVector3D camera_right(cos(y), 0, sin(y));
    if (!keys.isEmpty()) {
        auto axis = [this](int a, int b) { return keys.contains(a) - keys.contains(b); };
        const auto motion = camera_front * axis(Qt::Key_W, Qt::Key_S) + camera_right * axis(Qt::Key_D, Qt::Key_A);
        const float delta_time = qMin(timer.restart() / 1000.f, 0.1f);
        camera_pos += motion.normalized() * delta_time;
    }
    QMatrix4x4 view;
    const QVector3D camera_target = camera_pos + camera_front;
    const QVector3D up(0, 1, 0);
    view.lookAt(camera_pos, camera_target, up);
    return view;
}

Window::~Window()
{
    if (!isValid())
        return;
    makeCurrent();
    vao.destroy();
    vbo.destroy();
    ibo.destroy();
    doneCurrent();
}

void Window::onInit()
{
    if (!sp.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/morph.vert")
        || !sp.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/phong.frag")
        || !sp.link())
        qFatal("%s", qPrintable(sp.log()));

    Model model = loadModel(":/models/portal_gun.glb");
    index_count = model.indices.size();
    appendSphere(model);
    sphere_index_count = model.indices.size() - index_count;
    vao.create();
    vao.bind();
    vbo.create();
    vbo.bind();
    vbo.allocate(model.vertices.data(), model.vertices.size() * sizeof(Vertex));
    ibo.create();
    ibo.bind();
    ibo.allocate(model.indices.data(), model.indices.size() * sizeof(quint32));

    sp.enableAttributeArray(0);
    sp.setAttributeBuffer(0, GL_FLOAT, offsetof(Vertex, pos), 3, sizeof(Vertex));
    sp.enableAttributeArray(1);
    sp.setAttributeBuffer(1, GL_FLOAT, offsetof(Vertex, norm), 3, sizeof(Vertex));
    vao.release();
    vbo.release();

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.13f, 0.18f, 1.f);
}

void Window::onResize(size_t width, size_t height)
{
    const float aspect = float(width) / height;
    const float h = 0.044f / qMin(1.f, aspect);
    projection.setToIdentity();
    projection.frustum(-h * aspect, h * aspect, -h, h, 0.1f, 20.f);
}

void Window::onRender()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    const auto view = cameraView();
    auto model_view = view;
    model_view.rotate(70.f, 0, 1, 0);
    const float angle = qDegreesToRadians(float(azimuth));
    const float height = qDegreesToRadians(float(elevation));
    const QVector3D light_dir(sin(angle) * cos(height), sin(height), cos(angle) * cos(height));
    const float center_depth = qMax(0.1f, -view.map(QVector3D()).z());

    sp.bind();
    sp.setUniformValue("light_dir", view.mapVector(light_dir.normalized()));
    sp.setUniformValue("directional_intensity", lighting == Lighting::Spot ? 0.f : directional_intensity * 0.01f);
    sp.setUniformValue("spot_intensity", lighting == Lighting::Directional ? 0.f : spot_intensity * 0.01f);
    sp.setUniformValue("beam_slope", spot_radius * 0.01f / center_depth);
    sp.setUniformValue("transition", transition_percent * 0.01f);
    sp.setUniformValue("shininess", float(shininess));
    sp.setUniformValue("model_view", model_view);
    sp.setUniformValue("projection", projection);
    vao.bind();
    sp.setUniformValue("morph", morph * 0.01f);
    if (morph > 0) {
        sp.setUniformValue("core", 1);
        const auto offset = reinterpret_cast<const void *>(index_count * sizeof(quint32));
        glDrawElements(GL_TRIANGLES, sphere_index_count, GL_UNSIGNED_INT, offset);
    }
    if (morph < 100) {
        sp.setUniformValue("core", 0);
        glDrawElements(GL_TRIANGLES, index_count, GL_UNSIGNED_INT, nullptr);
    }
    vao.release();
    sp.release();
    update();
}
