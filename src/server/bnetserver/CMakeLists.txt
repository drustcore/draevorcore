# Copyright (C) 2008-2016 TrinityCore <http://www.trinitycore.org/>
#
# Ported into Draenor-Core to bring TrinityCore's real Battle.net
# authentication protocol (Boost.Asio based) alongside the existing
# ACE-based authserver. This target is intentionally isolated from the
# rest of the codebase's vendored dep/boost (1.60, no Asio) and instead
# points at a full system Boost 1.83 install (has Asio + compiled libs),
# since bnetserver only links against `shared`, which has zero boost
# dependencies of its own.

########### bnetserver ###############

file(GLOB_RECURSE sources_authentication Authentication/*.cpp Authentication/*.h)
file(GLOB_RECURSE sources_realms Realms/*.cpp Realms/*.h)
file(GLOB_RECURSE sources_server Server/*.cpp Server/*.h)
file(GLOB_RECURSE sources_packets Packets/*.cpp Packets/*.h)
file(GLOB_RECURSE sources_realm Realm/*.cpp Realm/*.h)
file(GLOB sources_localdir *.cpp *.h)

set(bnetserver_SRCS
  ${bnetserver_SRCS}
  ${sources_authentication}
  ${sources_realms}
  ${sources_server}
  ${sources_packets}
  ${sources_realm}
  ${sources_localdir}
)

if( WIN32 )
  set(bnetserver_SRCS
    ${bnetserver_SRCS}
    ${sources_Debugging}
  )
  if ( MSVC )
    set(bnetserver_SRCS
      ${bnetserver_SRCS}
      bnetserver.rc
    )
  endif ()
endif()

if( WIN32 )
  set(BNET_BOOST_ROOT "C:/local/boost_1_83_0")
else()
  # Linux: system Boost (Ubuntu 24.04 ships 1.83, same as the Windows install)
  find_package(Boost 1.83 REQUIRED COMPONENTS system thread program_options date_time)
  set(BNET_BOOST_ROOT ${Boost_INCLUDE_DIRS})
endif()

include_directories(
  ${CMAKE_BINARY_DIR}
  ${CMAKE_SOURCE_DIR}/dep/g3dlite/include
  ${CMAKE_SOURCE_DIR}/src/server/shared
  ${CMAKE_SOURCE_DIR}/src/server/shared/Configuration
  ${CMAKE_SOURCE_DIR}/src/server/shared/Database
  ${CMAKE_SOURCE_DIR}/src/server/shared/Debugging
  ${CMAKE_SOURCE_DIR}/src/server/shared/Packets
  ${CMAKE_SOURCE_DIR}/src/server/shared/Cryptography
  ${CMAKE_SOURCE_DIR}/src/server/shared/Cryptography/Authentication
  ${CMAKE_SOURCE_DIR}/src/server/shared/Logging
  ${CMAKE_SOURCE_DIR}/src/server/shared/Threading
  ${CMAKE_SOURCE_DIR}/src/server/shared/Utilities
  ${CMAKE_SOURCE_DIR}/src/server/shared/Reporting
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/Authentication
  ${CMAKE_CURRENT_SOURCE_DIR}/Realms
  ${CMAKE_CURRENT_SOURCE_DIR}/Realm
  ${CMAKE_CURRENT_SOURCE_DIR}/Server
  ${CMAKE_CURRENT_SOURCE_DIR}/Packets
  ${CMAKE_CURRENT_SOURCE_DIR}/Networking
  ${MYSQL_INCLUDE_DIR}
  ${OPENSSL_INCLUDE_DIR}
  ${ACE_INCLUDE_DIR}
  ${BNET_BOOST_ROOT}
)

if( WIN32 )
  link_directories(${BNET_BOOST_ROOT}/lib64-msvc-14.3)
endif()

GroupSources(${CMAKE_CURRENT_SOURCE_DIR})

add_executable(bnetserver
  ${bnetserver_SRCS}
)
set_property(TARGET bnetserver PROPERTY FOLDER "server")

add_dependencies(bnetserver revision.h)

if ( MSVC )
  target_compile_options(bnetserver PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/BnetBoostFix.h")
else()
  target_compile_options(bnetserver PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/BnetBoostFix.h)
endif()

target_link_libraries(bnetserver
  shared
  ${MYSQL_LIBRARY}
  ${OPENSSL_LIBRARIES}
  ${OPENSSL_EXTRA_LIBRARIES}
)

if( UNIX )
  target_link_libraries(bnetserver
    ${Boost_LIBRARIES}
    ${ACE_LIBRARY}
    ${READLINE_LIBRARY}
    ${ZLIB_LIBRARIES}
    ${CMAKE_THREAD_LIBS_INIT}
  )
endif()

if( WIN32 )
  if ( MSVC )
    add_custom_command(TARGET bnetserver
      POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/bnetserver.conf.dist ${CMAKE_BINARY_DIR}/bin/$(ConfigurationName)/
    )
  elseif ( MINGW )
    add_custom_command(TARGET bnetserver
      POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/bnetserver.conf.dist ${CMAKE_BINARY_DIR}/bin/
    )
  endif()
endif()

if( UNIX )
  install(TARGETS bnetserver DESTINATION bin)
  install(FILES  bnetserver.conf.dist DESTINATION ${CONF_DIR})
elseif( WIN32 )
  install(TARGETS bnetserver DESTINATION "${CMAKE_INSTALL_PREFIX}")
  install(FILES bnetserver.conf.dist DESTINATION "${CMAKE_INSTALL_PREFIX}")
endif()
