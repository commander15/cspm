#include "updatecommand.h"

UpdateCommand::UpdateCommand()
    : manager(this)
{}

void UpdateCommand::init(QCommandLineParser &parser)
{
    //
}

int UpdateCommand::run(QCommandLineParser &parser)
{
    if (!manager.updatePackages())
        return 1;

    return 0;
}
