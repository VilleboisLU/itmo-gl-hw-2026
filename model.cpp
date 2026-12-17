#include "model.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMatrix4x4>
#include <QtEndian>
#include <algorithm>
#include <cstring>
#include <cmath>

Model loadModel(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Cannot open %s", qPrintable(path));
    const auto bytes = file.readAll();
    const auto json_size = qFromLittleEndian<quint32>(bytes.constData() + 12);
    const auto doc = QJsonDocument::fromJson(bytes.mid(20, json_size)).object();
    const QByteArrayView bin = QByteArrayView(bytes).sliced(28 + json_size);
    auto view = [&](int id) {
        const auto v = doc["bufferViews"][id];
        return bin.mid(v["byteOffset"].toInt(), v["byteLength"].toInt());
    };
    auto accessor = [&](QJsonValue id, int stride, int type) {
        const auto a = doc["accessors"][id.toInt(-1)];
        const int index = a["bufferView"].toInt(-1);
        auto data = view(index).mid(a["byteOffset"].toInt(), a["count"].toInt() * stride);
        if (a["componentType"].toInt() != type || data.size() != a["count"].toInt() * stride
            || doc["bufferViews"][index]["byteStride"].toInt(stride) != stride)
            qFatal("Unsupported accessor in %s", qPrintable(path));
        return data;
    };
    Model mesh;
    auto visit = [&](auto &self, int id, QMatrix4x4 world) -> void {
        const auto node = doc["nodes"][id];
        const auto matrix = node["matrix"].toArray();
        if (!matrix.isEmpty()) {
            QMatrix4x4 local;
            for (int i = 0; i < 16; ++i)
                local.data()[i] = matrix[i].toDouble();
            world *= local;
        }
        for (auto child : node["children"].toArray())
            self(self, child.toInt(), world);
        if (node["mesh"].isUndefined())
            return;
        for (auto item : doc["meshes"][node["mesh"].toInt()]["primitives"].toArray()) {
            const auto p = item.toObject();
            const auto attr = p["attributes"];
            auto pos = accessor(attr["POSITION"], 12, 5126);
            auto normals = accessor(attr["NORMAL"], 12, 5126);
            auto indices = accessor(p["indices"], 4, 5125);
            const quint32 base = mesh.vertices.size();
            if (normals.size() != pos.size() || indices.size() % 12 != 0)
                qFatal("Invalid triangle mesh");
            for (int i = 0; i < pos.size(); i += 12) {
                float xyz[3], n[3];
                std::memcpy(xyz, pos.data() + i, 12);
                std::memcpy(n, normals.data() + i, 12);
                mesh.vertices.push_back({ world.map({ xyz[0], xyz[1], xyz[2] }),
                    world.mapVector({ n[0], n[1], n[2] }).normalized() });
            }
            for (int i = 0; i < indices.size(); i += 4)
                mesh.indices.push_back(base + qFromLittleEndian<quint32>(indices.data() + i));
        }
    };
    for (auto root : doc["scenes"][doc["scene"].toInt()]["nodes"].toArray())
        visit(visit, root.toInt(), QMatrix4x4());
    if (mesh.vertices.empty() || mesh.indices.empty())
        qFatal("Empty model");

    QVector3D lo = mesh.vertices.front().pos, hi = lo;
    for (const auto &v : mesh.vertices)
        for (int i = 0; i < 3; ++i) {
            lo[i] = std::min(lo[i], v.pos[i]);
            hi[i] = std::max(hi[i], v.pos[i]);
        }
    const auto size = hi - lo;
    const float scale = 2.f / std::max({ size.x(), size.y(), size.z() });
    for (auto &v : mesh.vertices)
        v.pos = (v.pos - (hi + lo) * 0.5f) * scale;
    return mesh;
}

void appendSphere(Model &model)
{
    constexpr int rings = 96, sectors = 192;
    constexpr float pi = 3.14159265f;
    const quint32 base = model.vertices.size();
    for (int i = 0; i <= rings; ++i) {
        const float theta = pi * i / rings;
        const float r = (i == 0 || i == rings) ? 0.f : std::sin(theta);
        for (int j = 0; j < sectors; ++j) {
            const float phi = 2.f * pi * j / sectors;
            const QVector3D p(r * std::cos(phi), std::cos(theta), r * std::sin(phi));
            model.vertices.push_back({ p, p });
            if (i == rings)
                continue;
            const quint32 a = base + i * sectors + j;
            const quint32 b = base + i * sectors + (j + 1) % sectors;
            if (i > 0)
                model.indices.insert(model.indices.end(), { a, b, a + sectors });
            if (i < rings - 1)
                model.indices.insert(model.indices.end(), { b, b + sectors, a + sectors });
        }
    }
}
