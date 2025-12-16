function(Link_Libraries_Source TARGET_NAME)
    get_target_property(LINK_LIBS ${TARGET_NAME} INTERFACE_LINK_LIBRARIES)

    if(NOT LINK_LIBS)
        set(LINK_LIBS "")
    endif()

    target_link_libraries(${CMAKE_PROJECT_NAME} ${LINK_LIBS})
    message("链接${TARGET_NAME}中的${LINK_LIBS}")
endfunction()