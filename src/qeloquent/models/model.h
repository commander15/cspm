#ifndef MODEL_H
#define MODEL_H

#include <QEloquent/model.h>
#include <QEloquent/data.h>

class Model : public QEloquent::SmartModel
{
    Q_GADGET

public:
    Model() : QEloquent::SmartModel(IntegerID) {}
    int id() const { return QEloquent::SmartModel::id<int>(); }
};

using QEloquent::ID;
using QEloquent::Timestamp;
using QEloquent::Data;
using QEloquent::ModelHelpers;
using QEloquent::Relation;
using QEloquent::Collection;
using QEloquent::QueryBuilder;

#endif // MODEL_H
