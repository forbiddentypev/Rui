add_library(WrydenSkills STATIC
    Loader/SkillLoader.cpp
)
WrydenConfigureTarget(WrydenSkills)
target_include_directories(WrydenSkills SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenSkills PUBLIC WrydenCore)
