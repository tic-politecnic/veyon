include(BuildVeyonPlugin)

build_veyon_plugin(macos-platform
	NAME MacOSPlatform
	SOURCES
	MacOSPlatformPlugin.cpp
	MacOSPlatformPlugin.h
	MacOSCoreFunctions.cpp
	MacOSCoreFunctions.h
	MacOSFilesystemFunctions.cpp
	MacOSFilesystemFunctions.h
	MacOSInputDeviceFunctions.cpp
	MacOSInputDeviceFunctions.h
	MacOSNetworkFunctions.cpp
	MacOSNetworkFunctions.h
	MacOSServiceFunctions.cpp
	MacOSServiceFunctions.h
	MacOSSessionFunctions.cpp
	MacOSSessionFunctions.h
	MacOSUserFunctions.cpp
	MacOSUserFunctions.h
)

target_link_libraries(macos-platform PRIVATE Qt${QT_MAJOR_VERSION}::Network)
