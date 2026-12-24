set(CMAKE_INCLUDE_CURRENT_DIR ON)

qt_add_executable(cspm main.cpp
    core/command.h core/command_p.h core/command.cpp
    pm/steps/packagestep.h pm/steps/packagestep.cpp
    pm/steps/packagefetchstep.h pm/steps/packagefetchstep.cpp
    build/buildcommand.cpp build/buildcommand.h
    build/packagebuilder.h build/packagebuilder.cpp
    build/packagecontext.h build/packagecontext.cpp
    build/steps/packagecmakestep.h build/steps/packagecmakestep.cpp
    utils/json.cpp utils/json.h
    utils/locator.h utils/locator.cpp
    pm/commands/updatecommand.cpp pm/commands/updatecommand.h
    pm/commands/installcommand.cpp pm/commands/installcommand.h
    pm/commands/removecommand.cpp pm/commands/removecommand.h
    pm/commands/upgradecommand.h pm/commands/upgradecommand.cpp
    pm/packagemanager.h pm/packagemanager.cpp
    utils/http.h utils/http.cpp
    utils/string.h utils/string.cpp
    pm/steps/packageinstallstep.h pm/steps/packageinstallstep.cpp
    core/error.h core/error.cpp
    core/error_codes.h
    resources.qrc
    utils/db.h utils/db.cpp
    qeloquent/qeloquent.h
    qeloquent/models/model.h
    qeloquent/models/package.h qeloquent/models/package.cpp
    qeloquent/migrations/v1_migrations.h
    qeloquent/qeloquent.cpp
    pm/packageartifact.h pm/packageartifact.cpp
    pm/packagebuild.h pm/packagebuild.cpp
)

target_compile_definitions(cspm PRIVATE
    CSPM_VERSION="${PROJECT_VERSION}"
)

if (CSPM_REGISTRY_URL)
    target_compile_definitions(cspm PRIVATE CSPM_REGISTRY_URL="${CSPM_REGISTRY_URL}" CSPM_DEV)
endif()

target_link_libraries(cspm PRIVATE Qt6::Core Qt6::Network Qt6::Sql nlohmann_json nlohmann_json_schema_validator QEloquent)

include(GNUInstallDirs)
install(TARGETS cspm RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})