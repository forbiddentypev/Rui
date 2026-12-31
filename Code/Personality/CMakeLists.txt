add_library(WrydenPersonality STATIC
    Profiles/PersonalityProfile.cpp
)
WrydenConfigureTarget(WrydenPersonality)
target_include_directories(WrydenPersonality SYSTEM PRIVATE "${PROJECT_SOURCE_DIR}/ThirdParty")
target_link_libraries(WrydenPersonality PUBLIC WrydenCore)
