#pragma once

#include "openglwidget.h"
#include <QElapsedTimer>
#include <QSet>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>

class Window : public OpenGLWidget {
public:
    Window();
    ~Window() override;

private:
    void onInit() override;
    void onRender() override;
    void onResize(size_t width, size_t height) override;

    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    QMatrix4x4 cameraView();

    QVector3D camera_pos { 0, 0.85f, 2.8f };
    float yaw = 0, pitch = -16.89f;
    QSet<int> keys;
    QElapsedTimer timer;
    QPoint last_mouse;
    bool rotating = false;

    int morph = 0;
    enum class Lighting { Directional, Spot };
    Lighting lighting = Lighting::Directional;
    int directional_intensity = 85, azimuth = -45, elevation = 45;
    int spot_intensity = 100, spot_radius = 73, transition_percent = 25;
    int shininess = 48;

    QOpenGLShaderProgram sp;
    QOpenGLVertexArrayObject vao;
    QOpenGLBuffer vbo;
    QOpenGLBuffer ibo { QOpenGLBuffer::IndexBuffer };
    int index_count = 0, sphere_index_count = 0;
    QMatrix4x4 projection;
};
