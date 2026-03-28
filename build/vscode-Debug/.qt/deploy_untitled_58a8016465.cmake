include("D:/QtProject/untitled/build/vscode-Debug/.qt/QtDeploySupport.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/untitled-plugins.cmake" OPTIONAL)
set(__QT_DEPLOY_I18N_CATALOGS "qtbase;qtserialport")

qt6_deploy_runtime_dependencies(
    EXECUTABLE "D:/QtProject/untitled/build/vscode-Debug/untitled.exe"
    GENERATE_QT_CONF
)
