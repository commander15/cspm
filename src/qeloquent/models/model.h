#ifndef MODEL_H
#define MODEL_H

#include <QEloquent/model.h>
#include <QEloquent/modelhelpers.h>
#include <QEloquent/data.h>

#include <QDateTime>

class Model : public QEloquent::SmartModel
{
    Q_GADGET

public:
    int id() const { return QEloquent::SmartModel::id<int>(); }

protected:
    template<typename T> Model(T *self) : QEloquent::SmartModel(self, IntegerID) {}
};

using QEloquent::ID;
using QEloquent::Timestamp;
using QEloquent::Data;
using QEloquent::ModelHelpers;
using QEloquent::Relation;
using QEloquent::Collection;
using QEloquent::QueryBuilder;

#endif // MODEL_H
