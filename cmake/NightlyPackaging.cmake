set(GLYPHBIRD_BUILD_ID "local" CACHE STRING "Nightly artifact build identifier")
if(NOT GLYPHBIRD_BUILD_ID MATCHES "^[A-Za-z0-9][A-Za-z0-9.-]*$")
    message(FATAL_ERROR "GLYPHBIRD_BUILD_ID must contain only letters, digits, dots and hyphens.")
endif()

# MSI compares three fields. Reserve build 0 for local and other unnumbered packages.
set(nightly_msi_build 0)
if(GLYPHBIRD_BUILD_ID MATCHES "^([0-9]+)(-g[0-9A-Fa-f]+)?$")
    string(REGEX REPLACE "^0+" "" nightly_msi_build "${CMAKE_MATCH_1}")
    if(nightly_msi_build STREQUAL "" OR nightly_msi_build GREATER 65535)
        message(FATAL_ERROR "The numbered GLYPHBIRD_BUILD_ID must use an MSI build number from 1 to 65535.")
    endif()
endif()

install(TARGETS glyphbird RUNTIME DESTINATION .)

set(nightly_artifact_name "glyphbird-${PROJECT_VERSION}-nightly.${GLYPHBIRD_BUILD_ID}-win-x64")
set(nightly_artifact_dir "${CMAKE_CURRENT_BINARY_DIR}/artifacts")

set(CPACK_GENERATOR "ZIP;WIX")
set(CPACK_PACKAGE_NAME "Glyphbird Nightly")
set(CPACK_PACKAGE_VENDOR "Glyphbird")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Glyphbird Nightly")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${nightly_msi_build}")
set(CPACK_PACKAGE_FILE_NAME "${nightly_artifact_name}")
set(CPACK_PACKAGE_DIRECTORY "${nightly_artifact_dir}")
set(CPACK_PACKAGE_EXECUTABLES glyphbird "Glyphbird Nightly")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NightlyNotice.txt")

set(CPACK_WIX_VERSION 4)
set(CPACK_WIX_ARCHITECTURE x64)
set(CPACK_WIX_INSTALL_SCOPE perUser)
set(CPACK_WIX_UPGRADE_GUID "1EAC14A4-9EC5-4C9C-AB73-6FF45B609134")
set(CPACK_WIX_ROOT "${CMAKE_CURRENT_BINARY_DIR}/tools/wix")
set(CPACK_WIX_PATCH_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NightlyInstallPath.xml")
include(CPack)

add_custom_target(package_nightly
    COMMAND "${CMAKE_COMMAND}" -E env "WIX_EXTENSIONS=${CPACK_WIX_ROOT}"
        "${CMAKE_CPACK_COMMAND}" --config "${CMAKE_CURRENT_BINARY_DIR}/CPackConfig.cmake"
    COMMAND "${CMAKE_COMMAND}" -E chdir "$<TARGET_PDB_FILE_DIR:glyphbird>"
        "${CMAKE_COMMAND}" -E tar cf "${nightly_artifact_dir}/${nightly_artifact_name}-symbols.zip"
        --format=zip "$<TARGET_PDB_FILE_NAME:glyphbird>"
    DEPENDS glyphbird
    USES_TERMINAL
    VERBATIM
)
