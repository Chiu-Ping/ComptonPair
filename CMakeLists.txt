cmake_minimum_required(VERSION 3.16...3.21)
project(CompatonPair)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
include(GNUInstallDirs)
set(COMPATON_PAIR_MACRO_INSTALL_SUBDIR "CompatonPair/macros")
set(macro_dir "${PROJECT_SOURCE_DIR}/macros")
set(macro_alias_dir "${PROJECT_BINARY_DIR}/macro_aliases")

option(WITH_GEANT4_UIVIS "Build with Geant4 UI and visualization drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

include(${Geant4_USE_FILE})

# Some Geant4 datasets were extracted into a second directory of the same name.
set(GEANT4_NESTED_DATASETS "")
foreach(dataset IN LISTS Geant4_DATASETS)
  set(dataset_path "${Geant4_DATASET_${dataset}_PATH}")
  get_filename_component(dataset_name "${dataset_path}" NAME)
  set(nested_path "${dataset_path}/${dataset_name}")
  if(IS_DIRECTORY "${nested_path}")
    string(APPEND GEANT4_NESTED_DATASETS
      "      {\"${Geant4_DATASET_${dataset}_ENVVAR}\", R\"(${nested_path})\"},\n")
  endif()
endforeach()
configure_file(include/Geant4DatasetFallbacks.hh.in Geant4DatasetFallbacks.hh @ONLY)

file(GLOB sources "${PROJECT_SOURCE_DIR}/src/*.cc")
file(GLOB headers "${PROJECT_SOURCE_DIR}/include/*.hh")
add_executable(CompatonPair ${sources} ${headers})
target_include_directories(CompatonPair PRIVATE
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_BINARY_DIR}")
target_compile_features(CompatonPair PRIVATE cxx_std_17)
target_link_libraries(CompatonPair PRIVATE ${Geant4_LIBRARIES})
# Geant4's shared libraries may live outside the executable's install prefix.
set_target_properties(CompatonPair PROPERTIES INSTALL_RPATH_USE_LINK_PATH TRUE)
target_compile_definitions(CompatonPair PRIVATE
  COMPATON_PAIR_MACRO_PATH=".:${macro_dir}:${macro_dir}/support:${macro_alias_dir}:${CMAKE_INSTALL_FULL_DATADIR}/${COMPATON_PAIR_MACRO_INSTALL_SUBDIR}"
)

function(install_macro_alias old_path preset)
  set(alias_file "${macro_alias_dir}/${old_path}")
  file(GENERATE OUTPUT "${alias_file}" CONTENT "/control/execute ${preset}\n")
  get_filename_component(alias_subdir "${old_path}" DIRECTORY)
  install(FILES "${alias_file}"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/${COMPATON_PAIR_MACRO_INSTALL_SUBDIR}/${alias_subdir}"
    COMPONENT Runtime
  )
endfunction()

install_macro_alias(batch/gamma_1mev_line_source_10k.mac compton.mac)
install_macro_alias(batch/gamma_8mev_pair_production.mac pair_production.mac)
install_macro_alias(visualization/detector_geometry.mac detector.mac)

install(TARGETS CompatonPair
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT Runtime
)
install(FILES macros/compton.mac macros/pair_production.mac macros/detector.mac
  DESTINATION "${CMAKE_INSTALL_DATADIR}/${COMPATON_PAIR_MACRO_INSTALL_SUBDIR}"
  COMPONENT Runtime
)
install(DIRECTORY macros/support/batch macros/support/common macros/support/visualization
  DESTINATION "${CMAKE_INSTALL_DATADIR}/${COMPATON_PAIR_MACRO_INSTALL_SUBDIR}"
  COMPONENT Runtime
  FILES_MATCHING PATTERN "*.mac"
)
