# Links Blood files in place of ESP-IDF's C files, without editing IDF.
#
# CMake includes this at the end of the app's project() call:
#
#   idf.py -DCMAKE_PROJECT_INCLUDE=<this file> "-DBLOOD_PORTS=ringbuf;gpio" build
#
# Each port is a directory, by its name under apps/esp-idf/ports or by its path, with its package and a port.cmake that calls
# blood_replace(). The Blood files become one object inside the component's own archive, under the
# name the C object had, so the component's linker.lf places it as it placed the C.
#
# BLOOD_COMPILER, BLOOD_ESP_CLANG (a directory holding bin/clang and the GNU assembler beside it) and BLOOD_STD (a sealed
# std store) come from the cache or the environment.
include_guard(GLOBAL)
set(BLOOD_ESP_IDF_DIR ${CMAKE_CURRENT_LIST_DIR}/..)
foreach(var BLOOD_COMPILER BLOOD_ESP_CLANG BLOOD_STD BLOOD_PORTS)
    if(NOT ${var})
        set(${var} $ENV{${var}})
    endif()
endforeach()

# blood_replace(COMPONENT <name> [TARGET <cmake target>] OBJECT <basename> [SOURCES <C file name>...] PACKAGE <dir>
#               [SHARED <module or file>...] [CONFIG <sdkconfig option>...] [WITHOUT <export>...] [ALIASES <name>=<export>...]
#               [RENAME <exported name>=<C name>...])
#
# Takes SOURCES out of COMPONENT and puts PACKAGE's object in, as <OBJECT>.blood.o. TARGET names the library when the
# component builds C files into another one than its own, as mbedtls does with mbedcrypto. layout.c beside the
# package, when there is one, is compiled in with them: it holds the C types to the offsets the Blood
# uses. Each SHARED one goes in beside idf.blood: a module of idf/ by its name, or another port's .blood
# file by its path, as C files share a private header. Each CONFIG option reaches
# the package as a constant of namespace sdkconfig: 0 or 1 for a
# switch, its value for a number. WITHOUT names exports this configuration's C file does not define: only the
# package's own calls reach one, and another object may define the name.
# Each of ALIASES is a second name of an export, at the same address: C's alias attribute.
# RENAME gives a symbol the C name Blood's compiler does not let a file export.
function(blood_replace)
    cmake_parse_arguments(arg "" "COMPONENT;TARGET;OBJECT;PACKAGE" "SOURCES;SHARED;CONFIG;WITHOUT;ALIASES;RENAME" ${ARGN})
    idf_component_get_property(lib ${arg_COMPONENT} COMPONENT_LIB)
    if(NOT TARGET ${lib})
        message(STATUS "Blood: ${arg_COMPONENT} is not in this app, so ${arg_OBJECT} stays out")
        return()
    endif()
    if(arg_TARGET)
        set(lib ${arg_TARGET})
    endif()
    get_target_property(sources ${lib} SOURCES)
    foreach(source ${arg_SOURCES})
        set(kept)
        set(found FALSE)
        foreach(item ${sources})
            get_filename_component(name ${item} NAME)
            if(name STREQUAL source)
                set(found TRUE)
            else()
                list(APPEND kept ${item})
            endif()
        endforeach()
        if(NOT found)
            message(FATAL_ERROR "Blood: ${arg_COMPONENT} does not build ${source}")
        endif()
        set(sources ${kept})
    endforeach()

    set(stage ${CMAKE_BINARY_DIR}/blood/${arg_OBJECT})
    file(REMOVE_RECURSE ${stage}/package)
    file(MAKE_DIRECTORY ${stage}/package)
    file(GLOB files ${arg_PACKAGE}/*.blood ${BLOOD_ESP_IDF_DIR}/idf/idf.blood)
    foreach(shared ${arg_SHARED})
        if(NOT shared MATCHES "\\.blood$")
            set(shared ${BLOOD_ESP_IDF_DIR}/idf/${shared}.blood)
        endif()
        # Spelled as the port that owns it spells it: ninja refuses one file under two names.
        cmake_path(NORMAL_PATH shared)
        list(APPEND files ${shared})
    endforeach()
    file(COPY ${files} DESTINATION ${stage}/package)
    # The copy is made here, so an edited source, or a new one, configures again.
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${files} ${arg_PACKAGE})
    set(text "/// This build's sdkconfig, as far as the port asks for it.\nnamespace sdkconfig;\n\n")
    # Those named here are the shared module's.
    set(options COMPILER_OPTIMIZATION_CHECKS_SILENT COMPILER_OPTIMIZATION_ASSERTIONS_DISABLE
                COMPILER_OPTIMIZATION_ASSERTIONS_SILENT LOG_MAXIMUM_LEVEL LOG_COLORS
                ESP_SYSTEM_SINGLE_CORE_MODE ESP_SYSTEM_ALLOW_RTC_FAST_MEM_AS_HEAP LOG_DEFAULT_LEVEL
                LOG_DYNAMIC_LEVEL_CONTROL FREERTOS_CHECK_PORT_CRITICAL_COMPLIANCE
                HAL_DEFAULT_ASSERTION_LEVEL ${arg_CONFIG})
    # A port may ask for one the shared module has already.
    list(REMOVE_DUPLICATES options)
    foreach(option ${options})
        set(value ${CONFIG_${option}})
        if(value STREQUAL "y")
            set(value 1)
        elseif(NOT value)
            set(value 0)
        elseif(value MATCHES "^-")
            # The constants are u32: -1 is its two's complement, as C passes it.
            math(EXPR value "${value} & 0xFFFFFFFF")
        endif()
        string(APPEND text "pub const ${option}: u32 = ${value}\n")
    endforeach()
    file(WRITE ${stage}/package/sdkconfig.blood "${text}")
    # COPY keeps each file's own time, so without this a port swapped for an older one would not rebuild.
    file(GLOB staged ${stage}/package/*.blood)
    file(TOUCH ${staged})

    # Every @export and @c_static is a root: what none of them reaches, strings included, stays out of the
    # object. C or the linker may be a static's only reader, so nothing in the archive need refer to it.
    # Only names go into the list: CMake takes the `[` that opens a table for the start of a quoted item, and
    # everything after it would be one element.
    set(roots)
    set(globals)
    foreach(file ${files})
        file(READ ${file} text)
        # Anywhere on a line but in a comment: a record left out here is one the linker never sees.
        string(REGEX REPLACE "//[^\n]*" "" text "${text}")
        # A name an @asm makes global, such as a constant others read from the symbol table: nothing refers to it.
        string(REGEX MATCHALL "\\.globa?l +[A-Za-z_][A-Za-z0-9_]*" found "${text}")
        foreach(line ${found})
            string(REGEX REPLACE ".* " "" name "${line}")
            list(APPEND globals ${name})
        endforeach()
        string(REGEX MATCHALL "@(export|c_static)\\(\"[^\"]+\"" found "${text}")
        foreach(line ${found})
            string(REGEX REPLACE ".*\"([^\"]+)\"" "\\1" name "${line}")
            if(NOT name IN_LIST arg_WITHOUT)
                list(APPEND roots -u ${name})
            endif()
        endforeach()
    endforeach()
    # An export starts its own section, .text.<name>.
    set(aliases)
    foreach(pair ${arg_ALIASES})
        string(REGEX MATCH "^(.+)=(.+)$" _ ${pair})
        list(APPEND aliases --add-symbol ${CMAKE_MATCH_1}=.text.${CMAKE_MATCH_2}:0,function,global)
    endforeach()
    # IDF's own choice between speed and size. Its two debugging levels, -Og and -O0, build for size here:
    # Blood's helpers are inlined at every level, and unoptimized they grow the code tenfold.
    if(CONFIG_COMPILER_OPTIMIZATION_PERF)
        set(opt 2)
    else()
        set(opt s)
    endif()

    # The names the object keeps: its exports and statics, and what a backtrace or a debugger shows.
    set(names --keep-symbol blood$* --keep-symbol __blood*)
    foreach(root ${roots})
        if(NOT root STREQUAL "-u")
            list(APPEND names --keep-symbol ${root})
        endif()
    endforeach()
    foreach(name ${globals})
        list(APPEND names --keep-symbol ${name})
    endforeach()
    set(renames)
    foreach(rename ${arg_RENAME})
        list(APPEND renames --redefine-sym ${rename})
        # objcopy asks for a name as it will be.
        string(REGEX REPLACE "^.+=" "" name ${rename})
        list(APPEND names --keep-symbol ${name})
    endforeach()

    # What Blood calls is the C entry, name and all, so one that is called stays the object's own.
    set(locals)
    foreach(name ${arg_WITHOUT})
        list(APPEND locals --localize-symbol ${name})
    endforeach()

    set(object ${stage}/${arg_OBJECT}.blood.o)
    # One relocatable object: the port, and the parts of Blood's library and runtime it uses, with every
    # name but its exports made local. Its COMDAT groups have done their work by then, and gcc's objects have
    # none. The app's own linker joins it, because only GNU ld keeps Xtensa's property tables right as it drops
    # sections, and without them the final link refuses to shorten a call. --no-relax leaves that to the final link:
    # here ld would merge the address words of several calls, and it removes only a word one call used.
    # Unlike lld, it keeps every undefined name the dropped code used, and one of those can pull an object out of an
    # archive. So a name that no relocation needs goes, unless it is in the list above. The stack note goes because one
    # object that has it makes GNU ld warn of every one that does not, and none of gcc's do.
    add_custom_command(OUTPUT ${object}
        COMMAND ${CMAKE_COMMAND} -E env BLOOD_STD_STORE=${BLOOD_STD} BLOOD_CC=${BLOOD_ESP_CLANG}/bin/clang
            ${BLOOD_COMPILER} build . --release --opt ${opt} --target esp32 --emit staticlib -o ${stage}/port.a
        COMMAND ${CMAKE_LINKER} -r --no-relax --gc-sections --force-group-allocation ${roots} --whole-archive ${stage}/port.a -o ${object}
        COMMAND ${CMAKE_OBJCOPY} --wildcard --strip-unneeded-symbol * ${names} --localize-hidden
            --remove-section .note.GNU-stack ${locals} ${aliases} ${renames} ${object}
        DEPENDS ${staged} ${BLOOD_COMPILER}
        WORKING_DIRECTORY ${stage}/package
        COMMENT "Building ${arg_OBJECT} of ${arg_COMPONENT} from Blood"
        VERBATIM)
    set_source_files_properties(${object} TARGET_DIRECTORY ${lib} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    # A target of this directory's own: a custom command's output is only known where it was added.
    add_custom_target(blood_${arg_OBJECT} DEPENDS ${object})
    add_dependencies(${lib} blood_${arg_OBJECT})
    list(APPEND sources ${object})
    # layout.cxx is the same for the types of a C++ file.
    foreach(layout ${arg_PACKAGE}/layout.c ${arg_PACKAGE}/layout.cxx)
        if(EXISTS ${layout})
            list(APPEND sources ${layout})
            # Where the component keeps its private headers.
            idf_component_get_property(component_dir ${arg_COMPONENT} COMPONENT_DIR)
            set_source_files_properties(${layout} TARGET_DIRECTORY ${lib} PROPERTIES INCLUDE_DIRECTORIES "${component_dir};${BLOOD_ESP_IDF_DIR}/idf")
        endif()
    endforeach()
    set_target_properties(${lib} PROPERTIES SOURCES "${sources}")
    # linker.lf beside the package places its own helpers, as a component's LDFRAGMENTS would.
    if(EXISTS ${arg_PACKAGE}/linker.lf)
        idf_build_set_property(__LDGEN_FRAGMENT_FILES ${arg_PACKAGE}/linker.lf APPEND)
    endif()
    message(STATUS "Blood: ${arg_COMPONENT} builds ${arg_OBJECT}.blood.o in place of ${arg_SOURCES}")
endfunction()

function(blood_ports)
    foreach(port ${BLOOD_PORTS})
        cmake_path(ABSOLUTE_PATH port BASE_DIRECTORY ${BLOOD_ESP_IDF_DIR}/ports)
        include(${port}/port.cmake)
    endforeach()
endfunction()

# IDF's project() adds the components after this file runs, so the swap waits for the end of the
# app's CMakeLists.txt.
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL blood_ports)
