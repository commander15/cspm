#ifndef QELOQUENT_ENTRYPOINT_H
#define QELOQUENT_ENTRYPOINT_H

#include <QEloquent/result.h>

namespace QEloquent {
class Connection;
}

class QEloquentBridge {
    using Connection = QEloquent::Connection;
    template<typename T> using Result = QEloquent::Result<T>;

public:
    static Result<Connection> init(const QString &dbFileName);
    static Result<int> migrate();
    static Result<int> seed();
};

#endif // QELOQUENT_ENTRYPOINT_H
