find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets StateMachine)

add_library(OnDutyPlugin MODULE
    ondutyplugin.cpp
    ondutystore.cpp
    ondutypage.cpp
    ondutymainpage.cpp
    ondutyconfigpage.cpp
    ondutyeditpage.cpp
    ondutyplugin.h
    ondutystore.h
    ondutypage.h
    ondutymainpage.h
    ondutyconfigpage.h
    ondutyeditpage.h
    resources.qrc
    metadata.json
)

target_link_libraries(OnDutyPlugin PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::StateMachine
    wecore
    wecore_embedded
    rostercore
)

if(WIN32)
    target_link_libraries(OnDutyPlugin PRIVATE user32 shell32)
endif()

set_target_properties(OnDutyPlugin PROPERTIES
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${WE_PACKAGES_DIR}/OnDuty"
    LIBRARY_OUTPUT_DIRECTORY "${WE_PACKAGES_DIR}/OnDuty"
)
