#ifndef MODEL_H
#define MODEL_H

#include <QEloquent/model.h>
#include <QEloquent/modelhelpers.h>
#include <QEloquent/data.h>

#include <QDateTime>

class Model : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id READ id WRITE setId FINAL)
    Q_PROPERTY(QEloquent::Timestamp createdAt MEMBER createdAt FINAL)
    Q_PROPERTY(QEloquent::Timestamp updatedAt MEMBER updatedAt FINAL)

public:
    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    QEloquent::Timestamp createdAt;
    QEloquent::Timestamp updatedAt;

protected:
    template<typename T> Model(T *self) : QEloquent::Model(self) {}

    int m_id = 0;
};

using QEloquent::ModelHelpers;
using QEloquent::Relation;
using QEloquent::Data;
using QEloquent::Timestamp;

#endif // MODEL_H
