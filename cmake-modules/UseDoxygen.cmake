find_package(Doxygen QUIET COMPONENTS doxygen OPTIONAL_COMPONENTS dot)

if(Doxygen_FOUND)
  set(YOUBOT_DOXYGEN_HAVE_DOT NO)
  if(TARGET Doxygen::dot)
    set(YOUBOT_DOXYGEN_HAVE_DOT YES)
  endif()

  configure_file("${PROJECT_SOURCE_DIR}/Doxyfile.in" Doxyfile @ONLY)
  add_custom_target(doc
    COMMAND Doxygen::doxygen "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/doc"
    COMMENT "Generating youBot API documentation"
    VERBATIM
  )
endif()
