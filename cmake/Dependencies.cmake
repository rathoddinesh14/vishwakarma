include(FetchContent)

# -------------------------------
# Aryabhatta - Mathematics dependency
# -------------------------------

function(vishwakarma_resolve_aryabhatta)
    option(
        VISHWAKARMA_FETCH_ARYABHATTA
        "Fetch Aryabhatta when no installed package is available"
        ON
    )

    set(
        VISHWAKARMA_ARYABHATTA_GIT_TAG
        "04408d3f001c037364f98807a2dca097b693c012"
        CACHE STRING
        "Aryabhatta Git commit or tag"
    )

    # Prefer an installed Aryabhatta package.
    find_package(Aryabhatta CONFIG QUIET)

    if(TARGET ARYABHATTA::Math)
        message(STATUS "Using installed Aryabhatta::Math")
        return()
    endif()

    if(NOT VISHWAKARMA_FETCH_ARYABHATTA)
        message(FATAL_ERROR
            "Aryabhatta was not found. Install Aryabhatta "
            "or enable VISHWAKARMA_FETCH_ARYABHATTA"
        )
    endif()

    message(STATUS "Fetching Aryabhatta mathematics library")

    # Disable Aryabhatta's standalone test suite.
    set(
        ARYABHATTA_BUILD_TESTS
        OFF
        CACHE BOOL
        "Disable Aryabhatta tests when used as a dependency"
        FORCE
    )

    FetchContent_Declare(
        aryabhatta
        GIT_REPOSITORY
            https://github.com/rathoddinesh14/Aryabhatta.git
        GIT_TAG
            ${VISHWAKARMA_ARYABHATTA_GIT_TAG}
    )

    FetchContent_MakeAvailable(aryabhatta)

    if(NOT TARGET Aryabhatta::Math)
        message(FATAL_ERROR
            "Aryabhatta did not define Aryabhatta::Math"
        )
    endif()

endfunction()

function(vishwakarma_resolve_glfw)
    find_package(glfw3 3.3 CONFIG QUIET)

    if(TARGET glfw)
        set(VISHWAKARMA_GLFW_TARGET glfw PARENT_SCOPE)
        return()
    elseif(TARGET glfw3::glfw)
        set(VISHWAKARMA_GLFW_TARGET glfw3::glfw PARENT_SCOPE)
        return()
    endif()

    if(UNIX AND NOT APPLE)
        find_package(X11 REQUIRED COMPONENTS Xrandr Xinerama Xi Xcursor)
    endif()

    message(STATUS "GLFW not found - fetching GLFW 3.4")
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
        GIT_SHALLOW TRUE
    )
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(glfw)

    if(TARGET glfw)
        set(VISHWAKARMA_GLFW_TARGET glfw PARENT_SCOPE)
    else()
        message(FATAL_ERROR "GLFW was fetched but did not define the glfw target")
    endif()
endfunction()

if(VISHWAKARMA_BUILD_TESTS)
    find_package(Catch2 3 CONFIG QUIET)
    if(NOT Catch2_FOUND)
        message(STATUS "Catch2 not found - fetching Catch2 3.7.1")
        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.7.1
            GIT_SHALLOW TRUE
        )
        set(CATCH_BUILD_TESTING OFF CACHE BOOL "" FORCE)
        set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
        set(CATCH_INSTALL_EXTRAS OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(Catch2)
        list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
    endif()
endif()
