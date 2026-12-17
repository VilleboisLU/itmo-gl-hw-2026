#pragma once

#include <QVector3D>
#include <vector>

struct Vertex {
    QVector3D pos;
    QVector3D norm;
};

struct Model {
    std::vector<Vertex> vertices;
    std::vector<quint32> indices;
};

Model loadModel(const QString &path);

void appendSphere(Model &model);
